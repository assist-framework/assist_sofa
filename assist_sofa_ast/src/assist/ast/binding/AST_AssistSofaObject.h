#pragma once

#include <sofa/helper/logging/Messaging.h>

#include <assist/core/model/Base.h>
#include <assist/ast/AstFactory.h>
#include <assist/ast/AstSaveStatus.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/ast/binding/AST_SofaParamsWrapper.h>
#include <assist/ast/binding/AST_SofaNodeLoaded.h>
#include <assist/ast/binding/AST_BaseParams.h>
#include <assist/ast/binding/AST_Container.h>

namespace assist::ast {

namespace AST_BaseAssistSofaWrapper {

    // SOFA's VisualModelImpl::parse() consumes the historical XML color
    // attribute through setColor(). It is not a Data field; the AST bridge
    // must not report it as an unknown attribute after ObjectFactory::createObject.
    // Limit this compatibility to OglModel to avoid accepting typos elsewhere.
    inline bool isLegacyOglColor(sofaplugin::AssistSofaObjectWrapper * object,
                                 const std::string & attribute) {
        return attribute == "color"
            && object->getClassName() == "OglModel"
            && object->getSofa()->findData("material") != nullptr;
    }

    // MechanicalObject::parse() and VisualModelImpl::parse() consume historical
    // scalar transform attributes before AST bindings are resolved. They are not
    // registered Data names: reporting them as unknown produces false errors.
    // Preserve them verbatim for round-trip compatibility with legacy SofaRoot XML.
    // Do not extend this exemption to other components or unknown attributes.
    inline bool isLegacySofaParsedTransform(sofaplugin::AssistSofaObjectWrapper * object,
                                           const std::string & attribute) {
        const auto cls = object->getClassName();
        const bool isMechanical = cls == "MechanicalObject";
        const bool isOgl = cls == "OglModel";
        if (!isMechanical && !isOgl) return false;

        const auto hasData = [object](const char * name) {
            return object->getSofa()->findData(name) != nullptr;
        };

        if (attribute == "dx" || attribute == "dy" || attribute == "dz")
            return hasData("translation");
        if (attribute == "rx" || attribute == "ry" || attribute == "rz")
            return hasData("rotation");
        if (attribute == "scale" || attribute == "sx" ||
            attribute == "sy" || attribute == "sz")
            return hasData("scale3d");

        if (isMechanical) {
            if (attribute == "dx2" || attribute == "dy2" || attribute == "dz2")
                return hasData("translation2");
            if (attribute == "rx2" || attribute == "ry2" || attribute == "rz2")
                return hasData("rotation2");
        }
        return false;
    }

    // Keep deprecated SOFA parse-time XML inputs observable without rejecting
    // scenes: SOFA already consumed their values before this AST load pass.
    // One non-fatal warning is emitted per legacy attribute on each load.
    inline void warnLegacySofaAttribute(sofaplugin::AssistSofaObjectWrapper * object,
                                        const std::string & attribute) {
        msg_warning("AST Sofa") << "Legacy XML attribute '" << attribute
                                 << "' on " << object->getClassName()
                                 << " '" << object->getName()
                                 << "' was accepted by the SOFA parser for compatibility; "
                                 << "prefer registered Data fields for new scenes.";
    }

    // Historical "_field" is a disabled XML setting, not a typo.
    // It must stay inert and editable. Recognize only a real underlying
    // SOFA Data/alias or an independently supported XML metadata field.
    inline bool isDisabledSofaXmlAttribute(sofaplugin::AssistSofaObjectWrapper * object,
                                           const std::string & attribute) {
        if (attribute.size() < 2 || attribute.front() != '_' || attribute[1] == '_')
            return false;
        const std::string active = attribute.substr(1);
        if (object->findSofaData(active)) return true;
        if (active == "src" || active == "name") return true;
        if (active == "template")
            return !object->getSofa()->getTemplateName().empty();
        return isLegacyOglColor(object, active)
            || isLegacySofaParsedTransform(object, active);
    }

    // A zero-valued printLog2 is a historical, disabled diagnostic switch.
    // This compatibility is intentionally not enabled for positive values.
    inline bool isLegacyDisabledSolverLog(sofaplugin::AssistSofaObjectWrapper * object,
                                          const std::string & attribute,
                                          const std::string & value) {
        if (attribute != "printLog2" || (value != "0" && value != "false"))
            return false;
        const auto cls = object->getClassName();
        return cls == "InvSimuGenericConstraintSolver" ||
               cls == "BlockGaussSeidelConstraintSolver";
    }

    bool load(sofaplugin::AssistSofaObjectWrapper * object,AstElement * elmt) {
        AstNodeElement * parent = elmt->as<AstNodeElement>();
        if (!parent) return false;

        for (auto it=object->getDataFields().cbegin();it!=object->getDataFields().cend();it++) {
            auto wrapper = sofaplugin::toAssistData(*it);
            if (wrapper) AstLoadFactory::invoke(wrapper,parent);
        }

        for (auto it=object->getDataAliases().cbegin();it!=object->getDataAliases().cend();it++) {
            auto wrapper = sofaplugin::toAssistData(it->second);
            if (wrapper) AstLoadFactory::invoke(wrapper,parent);
        }

        // Missing Data are excluded by the registered SOFA type policy;
        // do not assign a permanent FORCE_NOSAVE override to each field.

        if (auto pc = dynamic_cast<sofaplugin::BaseAssistInSofaObject*>(object)) {
            AST_ParamsContainer::load(pc,parent);
            AST_BaseLinkContainer::load(pc,parent);
            AST_TaskContainer::load(pc,parent);
        }

        //Capture all the data that are not loaded by params/data/tasks/assist-links...
        //If data are captured the Ast value is stored in the SaveStatus internal data
        //It not we store it in the SofaNodeLoaded of the component in order to restore all Ast params
        //This is iomportant since sofa has specific Ast tags that are not data or anything but used in canCreate methods
        object->internalData().get_or_create<SofaNodeLoaded>(parent);

        //Process sofa links AFTER the creation of SofaNodeLoaded structure
        //This enforces that links set from Ast will be restored in saved files !
        for (auto it=object->getSofa()->getLinks().cbegin();it!=object->getSofa()->getLinks().cend();it++) {
            auto attr = parent->getAttribute((*it)->getName());
            if (attr) attr->bind(object);
        }

        for (auto it=object->getSofa()->getLinkAliases().cbegin();it!=object->getSofa()->getLinkAliases().cend();it++) {
            auto attr = parent->getAttribute(it->first);
            if (attr) attr->bind(object);
        }

        //Process error for non captured data
        for (auto attr : parent->getAttributes()) {
            if (attr.first == "src") {
                attr.second->bind(object);
            } else if (attr.first == "manager" && object->getClassName() == "MCudaSparseLDLSolver") {
                // Historical solver factory consumes this constructor-only option.
                attr.second->bind(object);
            } else if (isLegacyOglColor(object, attr.first)) {
                // The legacy parser has already applied the RGBA color to material.
                // Preserve the original attribute for an editable AST round trip.
                warnLegacySofaAttribute(object, attr.first);
                attr.second->bind(object);
            } else if (isLegacySofaParsedTransform(object, attr.first)) {
                // SOFA's parse() already populated the corresponding transform Data.
                warnLegacySofaAttribute(object, attr.first);
                attr.second->bind(object);
            } else if (isLegacyDisabledSolverLog(object, attr.first,
                                                attr.second->getValue())) {
                msg_warning("AST Sofa") << "Ignored disabled legacy printLog2 on "
                                        << object->getClassName() << " '"
                                        << object->getName()
                                        << "'; original XML value preserved.";
                attr.second->bind(object);
            } else if (isDisabledSofaXmlAttribute(object, attr.first)) {
                // Keep spelling/value for AST save; never activate the Data.
                msg_warning("AST Sofa") << "Disabled XML attribute '" << attr.first
                                        << "' on " << object->getClassName()
                                        << " '" << object->getName()
                                        << "' ignored: '" << attr.first.substr(1)
                                        << "' exists. Value retained but inactive.";
                attr.second->bind(object);
            } else if (!attr.second->getBind() && object->findSofaData(attr.first)) {
                // SOFA parsed this field through a Data alias. Its wrapper uses
                // the canonical name, while SofaNodeLoaded keeps the XML name.
                attr.second->bind(object);
            } else if (! attr.second->getBind()) {
                std::cerr << "[Ast Sofa] " << object->getClassName() << " has no attribute '" << attr.second->getName() << "' cannot load attribute in node " << object->getName() << std::endl;
            }
        }

        parent->bind(object);

        return true;
    }

    bool save(sofaplugin::AssistSofaObjectWrapper * object,AstElement * elmt) {
        AstNodeElement * elm = elmt->as<AstNodeElement>();
        if (!elm) return false;

        // Runtime SOFA values and automatically created input/output proxies
        // are not user edits. For an imported component the literal AST is
        // authoritative, including connection paths, original spellings and
        // fields that SOFA does not expose as ordinary Data.
        // A user-edited (green widget) or force-saved Data is the exception.
        if (auto* loaded = object->internalData().get<SofaNodeLoaded>()) {
            for (const auto& [name, original] : loaded->m_originalAttributes) {
                if (!original || elm->isExcluded(name)) continue;
                auto attr = std::dynamic_pointer_cast<AstAttribute>(original->clone());
                const bool sourceHadConnection = attr->hasConnection();
                if (auto* sofaData = object->getSofa()->findData(name)) {
                    if (auto* wrapper = sofaplugin::toAssistData(sofaData)) {
                        auto* status = AstSaveStatus::forData(wrapper);
                        const bool preserveProxyOnly =
                            status && !status->wasUserEdited() &&
                            status->getMode() == AstSaveStatus::MODE_FORCE_NOSAVE;
                        // A connection-only SOFA Data may deliberately have
                        // no serialised value.  In a .flow file it can still
                        // be part of SofaRoot's public boundary, in which
                        // case dropping its original XML attribute would also
                        // drop the #/} proxy declaration needed on reload.
                        if (status && (status->wasUserEdited() ||
                                       status->getMode() == AstSaveStatus::MODE_FORCE_SAVE)) {
                            attr = AstAttribute::create(name);
                            if (!AstSaveStatus::writeAstValue(wrapper, attr)) continue;
                            attr->bind(wrapper);
                        }
                        // Derive exports from the live graph rather than
                        // preserving obsolete markers from the old format.
                        attr->setInProxyExport("");
                        attr->setOutProxyExport("");
                        attr->setInMultiplexExport("");
                        attr->setOutMultiplexExport("");
                        const bool hasProxy = save_proxies(wrapper, attr);

                        // An exported SOFA input is connected by its public
                        // block pin. Do not persist that edge a second time
                        // inside the SOFA XML Data attribute.
                        if (sourceHadConnection) {
                            // Recompute after a one-time legacy path migration.
                            // Preserve links even if a user edit replaced the
                            // original AstAttribute with a value-only one.
                            attr->clearConnectionPaths();
                            if (!attr->isInProxyExported())
                                save_connections(wrapper, attr);
                        }
                        if (preserveProxyOnly && !hasProxy) continue;
                        attr->bind(wrapper);
                    }
                }
                elm->addAttribute(attr);
            }

            // A field absent at load must not appear merely because SOFA
            // populated it while executing. Only explicit user changes may
            // introduce a new Data attribute in the source XML.
            for (auto* data : object->getDataFields()) {
                auto* wrapper = sofaplugin::toAssistData(data);
                if (!wrapper || loaded->m_originalAttributes.count(wrapper->getName()))
                    continue;
                auto* status = AstSaveStatus::forData(wrapper);
                auto attr = AstAttribute::create(wrapper->getName());
                bool saved = save_proxies(wrapper, attr);
                if (status && (status->wasUserEdited() ||
                               status->getMode() == AstSaveStatus::MODE_FORCE_SAVE))
                    saved |= AstSaveStatus::writeAstValue(wrapper, attr);
                // A newly exposed constraint/Jacobian/position Data needs
                // a proxy-only AST attribute even without a saved value.
                if (saved) {
                    attr->bind(wrapper);
                    elm->addAttribute(attr);
                }
            }
            // ASSIST endpoints hosted by a SOFA object are not SOFA Data.
            // Preserve their public exports too (constraints, IsoDOF data,
            // animation signals), while leaving imported SOFA values intact.
            if (auto* links = dynamic_cast<core::BaseLinkContainer*>(object))
                AST_BaseLinkContainer::save(links, elm);
            if (auto* tasks = dynamic_cast<core::TaskContainer*>(object))
                AST_TaskContainer::save(tasks, elm);
            elm->bind(object);
            return true;
        }

        // Newly created SOFA objects have no loaded AST to preserve.
        for (auto data : object->getDataFields()) {
            auto wrapper = sofaplugin::toAssistData(data);
            if (wrapper) AstSaveFactory::invoke(wrapper,elm);
        }

        if (auto pc = dynamic_cast<core::ParamsContainer*>(object)) {
            AST_ParamsContainer::save(pc,elm);
        }

        if (auto lc = dynamic_cast<core::BaseLinkContainer*>(object)) {
            AST_BaseLinkContainer::save(lc,elm);
        }

        if (auto tc = dynamic_cast<core::TaskContainer*>(object)) {
            AST_TaskContainer::save(tc,elm);
        }

        elm->bind(object);

        auto loaded = object->internalData().get<SofaNodeLoaded>();
        if (loaded) {
            for (auto it = loaded->m_loaded.cbegin();it != loaded->m_loaded.cend();it++) {
                if (elm->isExcluded(it->first) || elm->getAttribute(it->first)) continue;
                if (object->getSofa()->findData(it->first) ||
                    object->getSofa()->findLink(it->first) ||
                    (it->first == "manager" && object->getClassName() == "MCudaSparseLDLSolver") ||
                    isLegacyOglColor(object, it->first) ||
                    isLegacySofaParsedTransform(object, it->first) ||
                    isDisabledSofaXmlAttribute(object, it->first) ||
                    isLegacyDisabledSolverLog(object, it->first, it->second)) {
                    auto attr = AstAttribute::create(it->first);
                    // Native SOFA BaseLink fields (mstate/input/output/etc.)
                    // are not ordinary ASSIST Data. Preserve the source path
                    // verbatim instead of the potentially rewritten runtime
                    // link path. Only explicit GUI edits may replace Data.
                    attr->setValue(it->second);
                    elm->addAttribute(attr);
                    attr->bind(object);
                }
            }
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<sofaplugin::AssistSofaObjectWrapper>(&load);
        AstSaveFactory::add<sofaplugin::AssistSofaObjectWrapper>(&save);
    }
}

}
