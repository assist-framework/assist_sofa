#include <assist/sofaplugin/AssistSofaNode.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <sofa/simulation/Visitor.h>

namespace assist::sofaplugin {

void notifySofaVisitor(core::InternalSignal<SofaVisitorEvent>& signal,
                       sofa::simulation::Visitor* action,
                       SofaVisitorEvent::SOFA_TYPE type)
{
    std::vector<SofaVisitorEvent::DeferredTask> deferred;
    SofaVisitorEvent event(action, type, &deferred);
    signal.notify(&event);

    // Drain outside InternalSignal::notify(): listener inputs are no longer
    // marked as executing, so deferred work may safely launch other visitors.
    for (auto& task : deferred)
        task();
}

sofa::simulation::Node * AssistSofaNodeWrapper::add_node(const char* name)
{
    auto new_node = sofa::core::objectmodel::New<sofa::simulation::Node>();
    if(strlen(name) > 0)
        new_node->setName(name);
    else
        new_node->setName("Node");
    getSofaObject()->addChild(new_node);
    return new_node.get();
}

core::ContainerContext * AssistSofaNode::getContainerContext() const {
    auto * root = dynamic_cast<SofaRoot*>(getSofaObject()->getContext()->getRootContext());
    return root ? static_cast<core::ContainerContext*>(root) : nullptr;
}

class SignalledVisitor : public sofa::simulation::Visitor {
public:
    SignalledVisitor(sofa::simulation::Visitor * visitor, std::thread::id signalThread)
    : sofa::simulation::Visitor(visitor->execParams()), m_visitor(visitor), m_signalThread(signalThread) {
        canAccessSleepingNode = visitor->canAccessSleepingNode;
    }

    Result processNodeTopDown(sofa::simulation::Node * node) override {
        if (std::this_thread::get_id() == m_signalThread) {
            if (auto * wrapper = findAssistNode(node)) wrapper->notifyVisitor(m_visitor, SofaVisitorEvent::EVENT_START);
        }
        return m_visitor->processNodeTopDown(node);
    }

    void processNodeBottomUp(sofa::simulation::Node * node) override {
        m_visitor->processNodeBottomUp(node);
        if (std::this_thread::get_id() == m_signalThread) {
            if (auto * wrapper = findAssistNode(node)) wrapper->notifyVisitor(m_visitor, SofaVisitorEvent::EVENT_END);
        }
    }

    bool childOrderReversed(sofa::simulation::Node * node) override { return m_visitor->childOrderReversed(node); }
    bool treeTraversal(TreeTraversalRepetition & repeat) override { return m_visitor->treeTraversal(repeat); }
    const char * getCategoryName() const override { return m_visitor->getCategoryName(); }
    const char * getClassName() const override { return m_visitor->getClassName(); }
    std::string getInfos() const override { return m_visitor->getInfos(); }
    bool isThreadSafe() const override { return m_visitor->isThreadSafe(); }

private:
    sofa::simulation::Visitor * m_visitor;
    std::thread::id m_signalThread;
};

void executeSofaVisitorWithSignals(sofa::simulation::Node * root, sofa::simulation::Visitor * action, bool precomputedOrder, std::thread::id signalThread) {
    SignalledVisitor visitor(action, signalThread);
    root->sofa::simulation::Node::executeVisitor(&visitor, precomputedOrder);
}

} // namespace assist
