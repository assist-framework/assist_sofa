#pragma once

#include <sofa/core/objectmodel/BaseData.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/core/Context.h>
#include <sofa/simulation/graph/DAGNode.h>
#include <sofa/simulation/UpdateLinksVisitor.h>

namespace assist::sofaplugin {

class SofaRoot;


class SofaVisitorEvent : public core::TaskEvent {
public:
    typedef enum {
        EVENT_START,
        EVENT_END
    } SOFA_TYPE;

    SofaVisitorEvent(sofa::simulation::Visitor* action,SOFA_TYPE type)
        : m_action(action)
        , m_type(type) {}

    sofa::simulation::Visitor* m_action;
    SOFA_TYPE m_type;
};


class AssistNode : public sofa::simulation::graph::DAGNode, public core::InternalDataOwner   {
public:

    typedef boost::intrusive_ptr<AssistNode> SPtr;
//    typedef sofa::simulation::graph::DAGNode::SPtr SPtr;

    AssistNode()
    : m_internalData(this) {}

    core::InternalDataContainer & internalData() override { return m_internalData; }

//    void doExecuteVisitor(sofa::simulation::Visitor* action, bool precomputedOrder) override {
//        m_root->d_visitor.notify_event(action,SofaVisitorEvent::EVENT_START);
//        sofa::simulation::graph::DAGNode::doExecuteVisitor(action,precomputedOrder);
//        m_root->d_visitor.notify_event(action,SofaVisitorEvent::EVENT_END);
//    }

    const std::string & getName() const { return sofa::simulation::graph::DAGNode::getName(); }

    const std::string getPath() const {
        return getContext()->getRootContext()->getName() + "." + getPathName();
    }

    sofa::simulation::Node * getSofaObject() { return this; }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

//    void unregisterOutputSignal(core::BaseSignalOut * s) override {}

//    void registerOutputSignal(core::BaseSignalOut * s) override {}

//    void registerConnectable(core::BaseConnectable* l) override {}

//    void unregisterConnectable(core::BaseConnectable * l) override {}

//    void notify_connection(core::BaseConnectable * src,core::BaseConnectable * dst) {}

//    void notify_disconnection(core::BaseConnectable * src,core::BaseConnectable * dst) {}

//    inline core::InitSignalIn initSignal(core::BaseSignalIn * /*l*/, const char * name, const char * help) {
//        return core::InitSignalIn(name,help,this);
//    }

//    inline core::InitSignalOut initSignal(core::BaseSignalOut * /*l*/, const char * name, const char * help) {
//        return core::InitSignalOut(name,help,this);
//    }

    bool doAddObject(sofa::core::objectmodel::BaseObject::SPtr obj,  sofa::core::objectmodel::TypeOfInsertion insertionLocation = sofa::core::objectmodel::TypeOfInsertion::AtEnd) override {
        obj->setName(assist::core::ObjectFactory::generateUniqueName(obj->getClassName()));
        return sofa::simulation::graph::DAGNode::doAddObject(obj,insertionLocation);
    }


    void doAddChild(sofa::core::objectmodel::BaseNode::SPtr base_node) override {
        auto node = sofa::core::objectmodel::SPtr_dynamic_cast<sofa::simulation::Node>(base_node);
        if (! node) {
            std::cerr << "Sofa: cannot add child that is not a simulation::Node" << std::endl;
            return;
        }

        if (! sofa::core::objectmodel::SPtr_dynamic_cast<AssistNode>(node)) {
            auto new_node = AssistNode::SPtr(new AssistNode());

            while (node->object.size()) { new_node->moveObject(node->object[0]); }
            while (node->child.size()) { new_node->moveChild(node->child[0]); }

            sofa::core::objectmodel::BaseObjectDescription desc;
            for (auto it=node->getDataFields().cbegin();it!=node->getDataFields().cend();it++) {
                desc.setAttribute((*it)->getName(),(*it)->getValueString());
            }

            new_node->parse(&desc);
            sofa::simulation::graph::DAGNode::doAddChild(new_node);
        } else {
            sofa::simulation::graph::DAGNode::doAddChild(node);
        }
    }

private:
    core::InternalDataContainer m_internalData;

};

}

