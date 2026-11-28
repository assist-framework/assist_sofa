#pragma once

#include <assist/core/model/Base.h>
#include <assist/ast/AstFactory.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/ast/AstSaveStatus.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/ast/binding/AST_Utils.h>
#include <assist/core/helper/FileRepository.h>

namespace assist::ast {

namespace AST_AssistSofaParamsWrapper {

    class AssistSofaConnectionLoading : public AstConnection {
    public:

        typedef std::shared_ptr<AssistSofaConnectionLoading> SPtr;

        AssistSofaConnectionLoading(sofaplugin::AssistSofaParamsWrapper * data,core::ContainerContext * ctx, const AstConnectionPath & val)
        : m_wrapper(data)
        , m_context(ctx)
        , m_path(val)
        {}

        virtual ~AssistSofaConnectionLoading() {}

        bool do_load() override {
            if (m_path.node_attribute.empty()) {
                core::BaseDataSignal * node = dynamic_cast<core::BaseDataSignal*>(core::RootContext::getRootContext()->getData(m_path.path_node));
                if (node) {
                    m_wrapper->connect(node);
                    if (m_wrapper->isConnected(node)) {
                        ensureRootOwnedInputProxy(node);
                        return true;
                    } else {
                        error() << "[AST Sofa] Cannot connect sofadata " << m_wrapper->getName() << " with " << node->getName() << m_path.path_node;
                        return false;
                    }
                } else {
                    error() << "[AST Sofa] no node found with name " << m_path.path_node;
                    return false;
                }
            } else {
                const std::string & name_node_dst = m_path.path_node;
                const std::string & name_pin_dst = m_path.node_attribute;

                auto connectable = AstGetConnectableFactory::invoke(m_context,m_path);
                if (auto pin = dynamic_cast<core::BaseDataSignal*>(connectable)) {
                    m_wrapper->connect(pin);
                    if (m_wrapper->isConnected(pin)) {
                        ensureRootOwnedInputProxy(pin);
                        return true;
                    } else {
                        error() << "[AST Sofa] Cannot connect sofa path " << m_wrapper->getName() << " with " << m_path;
                        return false;
                    }
                } else {
                    error() << "[AST Sofa] no pin found with name " << name_pin_dst << " in node " << name_node_dst;
                    return false;
                }
            }


            error() << "[AST Sofa] " << m_wrapper->getName() << " not implemented connection to " << m_path << std::endl;
            return false;
        }

    private:
       void ensureRootOwnedInputProxy(core::BaseDataSignal* source) {
           // TEMPORARY 2026 IMPORT COMPATIBILITY. A SOFA Data field owned
           // directly by SofaRoot appears in its parent ASSIST context. The
           // standard input path validator does not detect that boundary.
           // Create its public input proxy only when an actual external link
           // has been installed, never on an unconnected private Data lookup.
           auto* owner = m_wrapper->getConnectableOwner();
           auto* boundary = dynamic_cast<core::BaseNodeContext*>(owner);
           auto* sourceOwner = source ? source->getConnectableOwner() : nullptr;
           if (!boundary || !sourceOwner || sourceOwner == owner) return;
           for (auto* ctx = sourceOwner->getContainerContext();
                ctx; ctx = ctx->getParent())
               if (ctx == boundary) return; // internal SOFA connection
           if (m_wrapper->isInputConnectable() &&
               !boundary->findExportedAsInput(m_wrapper))
               m_wrapper->exportInputToContext(boundary);
       }

       sofaplugin::AssistSofaParamsWrapper * m_wrapper;
       core::ContainerContext * m_context;
       AstConnectionPath m_path;
    };

    static bool save(sofaplugin::AssistSofaParamsWrapper * c, AstElement * elmt) {
        auto pc = elmt->as<AstNodeElement>();
        if (!pc) return false;

        auto attr = AstAttribute::create(c->getName());
        // Values, public exports and links are independent aspects.
        bool saved = false;
        saved |= save_value(c,attr);
        saved |= save_proxies(c,attr);
        saved |= save_connections(c,attr);
        if (saved) {
            pc->addAttribute(attr);
            attr->bind(c);
        }

        // pc->addChild(node);

        return true;
    }

    static bool load(sofaplugin::AssistSofaParamsWrapper * wrapper, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr_value = pc->getAttribute(wrapper->getName());
        if (! attr_value) return false;

        // These arrays may point forward to an ROI created later in the XML.
        // SofaRoot has installed their deferred path, but not the target yet.
        const std::string name = wrapper->getName();
        const bool deferredNumericLink = wrapper->getData()->parentData.isSet() &&
            (name == "indices" || name == "points" || name == "external_points" ||
             name == "inputIndex" || name == "iTetra" || name == "saggingIdx" ||
             name == "sliddingIdx" || name == "inputIndices" ||
             name == "first_point" || name == "second_point" || name == "isodof" ||
             name == "nestedDissectionLevel" || name == "diagToplot" || name == "accToplot");
        bool loadedParentLink = false;
        if (attr_value->hasValue() && !attr_value->getValue().empty() &&
            attr_value->getValue().front() == '@' &&
            (wrapper->getData()->getParent() != nullptr || deferredNumericLink)) {
            // The SOFA factory has already resolved this Data dependency.
            // Parsing its @path again as a literal can clear numeric arrays
            // (notably tetrahedra) while leaving a seemingly valid parent link.
            // Preserve every resolved SOFA Data link, plus the established
            // deferred numeric links whose targets will be resolved later.
            if (auto * status = AstSaveStatus::forData(wrapper))
                status->setLoadedValue(attr_value->getValue(), wrapper->getNbModification());
            loadedParentLink = true;
        }

        // Assets/... was resolved to a physical path during SOFA factory
        // creation. Re-applying the portable AST spelling here would undo the
        // resolution. Record that spelling only as the loaded/save value.
        bool loadedRuntimeAsset = false;
        const auto * assetNode = elmt->as<AstNodeElement>();
        const auto write = assetNode ? assetNode->getAttribute("write") : nullptr;
        const bool writableTransform = assetNode &&
            assetNode->getClassName() == "RWTransform" &&
            wrapper->getName() == std::string("filename") && write &&
            (write->getValue() == "true" || write->getValue() == "1");
        if (!writableTransform && attr_value->hasValue() &&
            attr_value->getValue().rfind("Assets/", 0) == 0 &&
            !core::helper::FileRepository::getFullPath(attr_value->getValue()).empty()) {
            if (auto * status = AstSaveStatus::forData(wrapper))
                status->setLoadedValue(attr_value->getValue(), wrapper->getNbModification());
            loadedRuntimeAsset = true;
        }

        // A literal value must never short-circuit proxy reconstruction.
        bool loaded = loadedParentLink || loadedRuntimeAsset;
        if (!loaded) loaded |= load_value(wrapper,attr_value);
        loaded |= load_proxies(wrapper,attr_value);
        loaded |= load_connections<sofaplugin::AssistSofaParamsWrapper,AssistSofaConnectionLoading>(
            wrapper,attr_value);
        if (loaded) attr_value->bind(wrapper);

        // if (auto attr = parent->Attribute(wrapper->getName())) {
        //     std::string val = attr->get();
        //     if (val.size() && val[0] == BaseConnectionLoading::linkStr()[0]) {
        //         parent->getRoot()->add_connection(AssistSofaConnectionLoading::SPtr(new AssistSofaConnectionLoading(wrapper,val)));
        //     }
        //     wrapper->internalData().get_or_create<SaveStatus>(val);
        //     attr->bind(wrapper);
        //     return true;
        // }

        return false;
    }

    // The AST connection dispatcher receives the destination first and the
    // resolved source endpoint second. SOFA Data wrappers are valid input
    // endpoints, not just values to be loaded and saved. Register their
    // connection handler so external Assist outputs can feed SOFA inputs.
    static bool connect(sofaplugin::AssistSofaParamsWrapper* target,
                        core::BaseConnectable* endpoint,
                        std::stringstream& error) {
        auto* source = dynamic_cast<core::BaseDataSignal*>(endpoint);
        if (!source) {
            error << "SOFA Data '" << target->getName()
                  << "' requires a BaseDataSignal source";
            return false;
        }
        if (!target->canConnect(source, &error))
            return false;

        target->connect(source);
        if (target->isConnected(source))
            return true;

        error << "SOFA Data '" << target->getName()
              << "' did not retain connection to '" << source->getName() << "'";
        return false;
    }

    static const bool pluginRegistered = [] {         AstLoadFactory::add<sofaplugin::AssistSofaParamsWrapper>(&load);
        AstSaveFactory::add<sofaplugin::AssistSofaParamsWrapper>(&save);
        AstConnectFactory::add<sofaplugin::AssistSofaParamsWrapper>(&connect);
        AstSaveStatusFactory::add<sofaplugin::AssistSofaParamsWrapper>(
            [](sofaplugin::AssistSofaParamsWrapper* data) {
                return data->internalData().get_or_create<AstSaveStatus>(
                    AstSaveStatus::MODE_FORCE_NOSAVE, true);
            });         return true;     }();

}

}
