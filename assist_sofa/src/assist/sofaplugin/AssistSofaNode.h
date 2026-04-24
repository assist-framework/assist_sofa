#pragma once

#include <sofa/core/objectmodel/BaseData.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/core/model/Context.h>
#include <sofa/simulation/Node.h>
#include <sofa/simulation/UpdateLinksVisitor.h>
#include <assist/sofaplugin/AssistSofaObject.h>

namespace assist::sofaplugin {

class AssistSofaNodeWrapper :  public virtual core::BaseConnectableOwner, public virtual core::InternalDataOwner, public virtual core::ParamsContainer {
public:

    AssistSofaNodeWrapper()
    : m_internalData(this) {}

    core::InternalDataContainer & internalData() override { return m_internalData; }

    virtual sofa::simulation::Node * getSofaObject() const = 0;

    virtual core::ContainerContext * getContainerContext() const override = 0;

    const char * getName() const override { return getSofaObject()->getName().c_str(); }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    Iterable<core::Connection> getConnections() const {
        auto res = core::makeMultiIterable<core::Connection>();

        for (unsigned i=0;i<getSofaObject()->object.size();i++) {
            auto assist = toAssistObject(this->getSofaObject()->object[i]);
            if (assist == NULL) continue;
            auto c_child = assist->getConnections();
            if (!c_child.empty()) res.add(std::move(c_child));
        }

        for (unsigned i=0;i<getSofaObject()->child.size();i++) {
            auto assist = toAssistNode(this->getSofaObject()->child[i]);
            if (assist == NULL) continue;
            auto c_child = assist->getConnections();
            if (!c_child.empty()) res.add(std::move(c_child));
        }

        return res;
    }

    bool isChild(core::BaseConnectableOwner * o) {
        if (o == this) return true;

        for (unsigned i=0;i<this->getSofaObject()->object.size();i++) {
            auto assist = toAssistObject(this->getSofaObject()->object[i].get());
            if (assist == NULL) continue;
            if (assist->isChild(o)) return true;
        }

        for (unsigned i=0;i<this->getSofaObject()->child.size();i++) {
            auto assist = toAssistNode(this->getSofaObject()->child[i].get());
            if (assist == NULL) continue;
            if (assist->isChild(o)) return true;
        }

        return false;
    }

    Iterable<core::BaseConnectable> getConnectable() const {
        return core::makeEmptyIterable<core::BaseConnectable>();
    }

private:
    core::InternalDataContainer m_internalData;

};


class SofaNodeWrapper :  public AssistSofaNodeWrapper {
public:

    SofaNodeWrapper(sofa::simulation::Node * node)
    : m_node(node)
    {}

    sofa::simulation::Node * getSofaObject() const override { return m_node; }

    core::ContainerContext * getContainerContext() const override {
        if (auto ctx = dynamic_cast<SofaRoot*>(m_node->getContext()->getRootContext())) return ctx->getContainerContext();
        return core::Context::getRootContext();
    }

private:
    sofa::simulation::Node * m_node;
};


class AssistSofaNodeOwner : public virtual AssistSofaNodeWrapper, public virtual sofa::simulation::Node, public virtual core::BaseLocalTask {
public:

    static const char * getDescription() {
        return R"(* Specific node to export signals. Use AssistNode in XML)";
    }

    SignalOut<SofaVisitorEvent> d_visitor;

    AssistSofaNodeOwner()
    : d_visitor(_init("visitor", "Signal to forward visitors in sofa"))
    , m_sofa_ownership(this){}

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    virtual ~AssistSofaNodeOwner() {
        destroySentinelle();
    }

    sofa::simulation::Node * getSofaObject() const override { return (sofa::simulation::Node *) this; }

    core::ContainerContext * getContainerContext() const override {
        if (auto ctx = dynamic_cast<SofaRoot*>(getContext()->getRootContext())) return ctx->getContainerContext();
        return core::Context::getRootContext();
    }

    unsigned execID() override { return 0; }

    BaseConnectableOwner * getConnectableOwner() const override { return (BaseConnectableOwner *) this; }

    const char * getName() const override {
        return sofa::simulation::Node::getName().c_str();
    }

    const char * getHelp() const override { return getDescription(); }

private:
    sofa::simulation::Node::SPtr m_sofa_ownership;
};



}

