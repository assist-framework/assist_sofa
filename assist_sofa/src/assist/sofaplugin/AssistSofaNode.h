#pragma once

#include <sofa/core/objectmodel/BaseData.h>
#include <assist/sofaplugin/SofaDataWrapper.h>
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


class AssistNode : public sofa::simulation::graph::DAGNode, public core::BaseLinkContainer {
public:

    AssistNode(SofaRoot * r) : m_root(r) {}

    void doExecuteVisitor(sofa::simulation::Visitor* action, bool precomputedOrder) override {
        m_root->d_visitor.notify_event(action,SofaVisitorEvent::EVENT_START);
        sofa::simulation::graph::DAGNode::doExecuteVisitor(action,precomputedOrder);
        m_root->d_visitor.notify_event(action,SofaVisitorEvent::EVENT_END);
    }

private:
    SofaRoot * m_root;
};

}

