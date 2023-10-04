#include <assist/sofa/SofaNode.h>
#include <assist/core/ObjectFactory.h>
#include <assist/sofa/SofaFactory.h>
#include <assist/sofa/SofaRoot.h>

namespace assist::sofaplugin {

PinSofaNode::PinSofaNode(const BaseLink::InitLink & init,SofaNode * node)
: assist::core::BaseDataLinkIn(init)
, m_internalData(this)
, m_node(node)
, m_caster(core::helper::CanCast::create(typeid(SofaRoot))) {
    init.m_owner->registerInputLink(this);
}

core::BaseDataContainer * PinSofaNode::getLinked() const {
    sofa::simulation::Node * parent_node = dynamic_cast<sofa::simulation::Node *>(m_node->getSofaObject()->getFirstParent());
    if (parent_node == NULL) return NULL;

    for (auto it=core::Context::getRootContext()->getDatas().cbegin();it!=core::Context::getRootContext()->getDatas().cend();it++) {
        if (std::shared_ptr<core::DataNode<SofaRoot>> data = std::dynamic_pointer_cast<core::DataNode<SofaRoot> >(*it)) {
            if (parent_node == data->getValue().getRoot()) return data.get();
        }
    }

    for (auto it=core::Context::getRootContext()->getTasks().cbegin();it!=core::Context::getRootContext()->getTasks().cend();it++) {
        if (SofaNode::SPtr sofanode = std::dynamic_pointer_cast<SofaNode>(*it)) {
            if (parent_node == sofanode->d_context.getValue().getRoot()) return &sofanode->d_context;
        }
    }

    return NULL;
}


bool PinSofaNode::canConnect(const std::type_info & l) {
    return true;//m_caster->canCast(l);
}

void PinSofaNode::connect(core::BaseDataContainer * l) {
    if (core::DataNode<SofaRoot> * data = dynamic_cast<core::DataNode<SofaRoot> *>(l)) {
        data->getValue().getRoot()->addChild(m_node->getSofaObject());
    } else if (core::BaseTDataContainer<SofaNode::DataSofaNode> * data = dynamic_cast<core::BaseTDataContainer<SofaNode::DataSofaNode> *>(l)) {
        data->getValue().getRoot()->addChild(m_node->getSofaObject());
    }
}

void PinSofaNode::disconnect(core::BaseDataContainer * ) {
    sofa::simulation::Node * parent = dynamic_cast<sofa::simulation::Node *>(m_node->getSofaObject()->getFirstParent());
    if (parent) parent->removeChild(m_node->getSofaObject());
}

void SofaNode::onEndAddObject(sofa::simulation::Node */*parent*/, sofa::core::objectmodel::BaseObject * child) {
    core::Context * ctx = core::Context::getRootContext();

    for (auto it=ctx->getTasks().cbegin();it!=ctx->getTasks().cend();it++) {
        if (SofaObject::SPtr sofa = std::dynamic_pointer_cast<SofaObject>(*it)) {
            if (sofa->getSofaObject() == child) return;
        }
    }

    auto obj = SofaFactory::create(core::ClassEntry::SPtr(new SofaEntrySofaObject(child)));
    SofaObject::SPtr assist_sofa = std::dynamic_pointer_cast<SofaObject>(obj);
    if (!obj) return;
    ctx->addTask(assist_sofa);
}


void SofaNode::onEndAddChild(sofa::simulation::Node */*parent*/, sofa::simulation::Node *child) {
    core::Context * ctx = core::Context::getRootContext();

    for (auto it=ctx->getTasks().cbegin();it!=ctx->getTasks().cend();it++) {
        if (SofaNode::SPtr sofa = std::dynamic_pointer_cast<SofaNode>(*it)) {
            if (sofa->getSofaObject() == child) return;
        }
    }

    auto obj = SofaFactory::create(core::ClassEntry::SPtr(new SofaEntrySofaNode(child)));
    SofaNode::SPtr assist_sofa = std::dynamic_pointer_cast<SofaNode>(obj);
    if (!assist_sofa) return;
    ctx->addTask(assist_sofa);
}


void SofaNode::onBeginRemoveChild(sofa::simulation::Node */*parent*/, sofa::simulation::Node *child) {
    core::Context * ctx = core::Context::getRootContext();

    for (auto it=ctx->getTasks().cbegin();it!=ctx->getTasks().cend();it++) {
        if (SofaNode::SPtr sofa = std::dynamic_pointer_cast<SofaNode>(*it)) {
            if (sofa->getSofaObject() == child) {
                if (sofa->isDynamic()) ctx->delTask(*it);
                return;
            }
        }
    }
}

void SofaNode::onBeginRemoveObject(sofa::simulation::Node */*parent*/,sofa::core::objectmodel::BaseObject *object) {
    core::Context * ctx = core::Context::getRootContext();

    for (auto it=ctx->getTasks().cbegin();it!=ctx->getTasks().cend();it++) {
        if (SofaObject::SPtr sofa = std::dynamic_pointer_cast<SofaObject>(*it)) {
            if (sofa->getSofaObject() == object) {
                if (sofa->isDynamic()) ctx->delTask(*it);
                return;
            }
        }
    }
}

int SofaNodeClass = core::RegisterObject("SofaNode")
.add_task<SofaNode>();


}

//
