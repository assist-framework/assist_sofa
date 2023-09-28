#pragma once

#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/objectmodel/BaseContext.h>
#include <sofa/core/objectmodel/Context.h>
#include <assist/sofa/data/SofaSimulation.h>
#include <sofa/core/objectmodel/DataCallback.h>
#include <assist/core/model/Base.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/model/TaskPolicy.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/type/Pair.h>
#include <assist/sofa/data/SofaSimulation.h>
#include <assist/core/Context.h>
#include <assist/sofa/SofaObject.h>
#include <assist/sofa/SofaNode.h>
#include <assist/core/factory/TaskFactory.h>
#include <sofa/simulation/MutationListener.h>
#include <sofa/core/ObjectFactory.h>
#include <assist/sofa/SofaFactory.h>
#include <sofa/core/objectmodel/BaseObjectDescription.h>

namespace assist::sofaplugin {

class SofaRoot : public BaseDataSofaContext, public sofa::simulation::MutationListener {
public:
    inline friend std::istream& operator >> ( std::istream& in, SofaRoot& ) { return in; }

    inline friend std::ostream& operator << ( std::ostream& out, const SofaRoot& ) { return out; }

    SofaRoot() {
        sofa::core::objectmodel::BaseObjectDescription desc;
        auto node = sofa::simulation::graph::DAGNode::create(NULL,&desc);
        setRoot(node);
    }

    friend void operator<<(const core::DataEvent_Create & init,SofaRoot & v) {
        core::BaseDataNode * node = init.getOwner();

        if (core::DataNode<SofaRoot> * dn = dynamic_cast<core::DataNode<SofaRoot>*>(node)) {
            v.m_node->setName(dn->d_name.getValue());
            dn->d_name.addCallback([v,dn]() {
                v.m_node->setName(dn->d_name.getValue());
            });
        }
    }

    friend void operator<<(const core::DataEvent_Init & ,SofaRoot & v) {
        sofa::simulation::getSimulation()->init(v.getRoot().get());
    }

    void onEndAddChild(sofa::simulation::Node */*parent*/, sofa::simulation::Node *child) {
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

    void onEndAddObject(sofa::simulation::Node * /*parent*/, sofa::core::objectmodel::BaseObject * child) {
        if (child->getClassName()=="RequiredPlugin") return;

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

    void onBeginRemoveChild(sofa::simulation::Node */*parent*/, sofa::simulation::Node *child) {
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

    void onBeginRemoveObject(sofa::simulation::Node */*parent*/,sofa::core::objectmodel::BaseObject *object) {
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

    sofa::simulation::Node::SPtr getRoot() const override { return m_node; }

    void setRoot(sofa::simulation::Node::SPtr r) {
        m_node = r;
        m_node->addListener(this);

        for (unsigned i=0;i<m_node->object.size();i++) {
            onEndAddObject(m_node.get(),m_node->object[i].get());
        }

        for (unsigned i=0;i<m_node->child.size();i++) {
            onEndAddChild(m_node.get(),m_node->child[i].get());
        }
    }

private:
    sofa::simulation::Node::SPtr m_node;
};

}
