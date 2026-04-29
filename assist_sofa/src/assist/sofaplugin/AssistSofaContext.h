#pragma once

#include <assist/core/model/Context.h>
#include <assist/sofaplugin/AssistSofaObject.h>

#include <sofa/core/objectmodel/BaseData.h>
#include <sofa/simulation/Node.h>
#include <sofa/simulation/UpdateLinksVisitor.h>
#include <sofa/simulation/Node.h>
#include <sofa/core/objectmodel/BaseComponent.h>
#include <sofa/simulation/MutationListener.h>
#include <assist/sofaplugin/AssistSofaNode.h>

namespace assist::sofaplugin {

class AssistSofaContext : public virtual core::SimpleTaskNode
                        , public virtual AssistSofaNodeWrapper
                        , public sofa::simulation::Node
                        , public sofa::simulation::MutationListener {
public:
    AssistSofaContext()
    : m_sofa_ownership(this){
        addListener(this);
    }

    const char * getName() const override { return core::BaseNode::getName(); }

    const std::type_info& getTypeInfo() const override { return typeid(AssistSofaContext); }

    core::ContainerContext * getContainerContext() const override { return core::SimpleTaskNode::getContainerContext(); }

    template<class T,class... ARGS>
    T * add_sofa(const char * name,ARGS... args) {
        auto res = sofa::core::objectmodel::New<T>(args...);
        res->setName(name);
        addObject(res);
        return res.get();
    }

    template<class... ARGS>
    sofa::simulation::Node* add_node(const char* name, ARGS... args)
    {
        auto node = sofa::core::objectmodel::New<sofa::simulation::Node>(args...);
        node->setName(name);
        addChild(node);
        return node.get();
    }

    inline void setName(const std::string & name) {
        core::BaseNode::setName(name);
        sofa::simulation::Node::setName(core::BaseNode::getName());
    }

    void onBeginAddChild(sofa::simulation::Node */*parent*/, sofa::simulation::Node *child) override {
        child->addListener(this);
    }

    void onBeginRemoveChild(sofa::simulation::Node */*parent*/, sofa::simulation::Node *child) override {
        child->removeListener(this);
    }

    void onBeginAddObject(Node */*parent*/,sofa::core::objectmodel::BaseComponent *object) override {
        if (BaseAssistInSofaObject * res = dynamic_cast<BaseAssistInSofaObject *>(object)) {
            res->object_added_in_sofa();
        }
    }

    void onBeginRemoveObject(Node */*parent*/, sofa::core::objectmodel::BaseComponent */*object*/) override {

    }

    sofa::simulation::Node * getSofaObject() const override { return m_sofa_ownership.get(); }


    Iterable<core::BaseConnectable> getConnectable() const override {
        return core::makeMultiIterable<core::BaseConnectable>()
                .addFilter(m_sofa_ownership->getDataFields(),[](sofa::core::objectmodel::BaseData* data) {
                    return (core::BaseConnectable*) sofaplugin::toAssistData(data);
                })
                .add(getConnectableParams())
                .addContainer(m_links)
                .addContainer(m_data_out)
                .addContainer(getOutputSignals())
                ;
    }

private:
    sofa::simulation::Node::SPtr m_sofa_ownership;
};

}

