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

namespace assist::sofaplugin {

class SofaRoot : public BaseDataSofaContext, public sofa::simulation::MutationListener {
public:
    inline friend std::istream& operator >> ( std::istream& in, SofaRoot& ) { return in; }

    inline friend std::ostream& operator << ( std::ostream& out, const SofaRoot& ) { return out; }

    SofaRoot() {
        sofa::core::objectmodel::BaseObjectDescription desc;
        m_node = sofa::simulation::graph::DAGNode::create(NULL,&desc);
        desc.setAttribute("name","root");
        sofa::simulation::getSimulation()->init(m_node.get());
        m_node->addListener(this);
    }

    friend void operator<<(core::DataEvent_Init & init,SofaRoot & v) {
        core::BaseDataNode * node = init.getOwner();

        if (core::DataNode<SofaRoot> * dn = dynamic_cast<core::DataNode<SofaRoot>*>(node)) {
            v.m_node->setName(dn->d_name.getValue());
            dn->d_name.addCallback([v,dn]() {
                v.m_node->setName(dn->d_name.getValue());
            });
        }
    }

    void onEndAddChild(sofa::simulation::Node *parent, sofa::simulation::Node *child) {
        core::Context * ctx = core::Context::getRootContext();

        for (auto it=ctx->getTasks().cbegin();it!=ctx->getTasks().cend();it++) {
            if (SofaNode::SPtr sofa = std::dynamic_pointer_cast<SofaNode>(*it)) {
                if (sofa->getSofaObject() == child) return;
            }
        }

        auto obj = SofaFactory::create(core::ClassEntry::SPtr(new SofaEntrySofaNode(child)));
        SofaNode::SPtr assist_sofa = std::dynamic_pointer_cast<SofaNode>(obj);
        if (!assist_sofa) return;
        assist_sofa->setSofaId();
        ctx->addTask(assist_sofa);
    }

    void onEndAddObject(sofa::simulation::Node * parent, sofa::core::objectmodel::BaseObject * child) {
        core::Context * ctx = core::Context::getRootContext();

        for (auto it=ctx->getTasks().cbegin();it!=ctx->getTasks().cend();it++) {
            if (SofaObject::SPtr sofa = std::dynamic_pointer_cast<SofaObject>(*it)) {
                if (sofa->getSofaObject() == child) return;
            }
        }

        auto obj = SofaFactory::create(core::ClassEntry::SPtr(new SofaEntrySofaObject(child)));
        SofaObject::SPtr assist_sofa = std::dynamic_pointer_cast<SofaObject>(obj);
        if (!obj) return;
        assist_sofa->setSofaId();
        ctx->addTask(assist_sofa);
    }

    sofa::simulation::Node::SPtr getRoot() const override { return m_node; }

private:
    sofa::simulation::graph::DAGNode::SPtr m_node;
};

}

namespace assist::core {

static void load_sofa_root(core::helper::TreeElement::SPtr c,sofa::simulation::Node * ctx) {

    sofa::core::objectmodel::BaseObjectDescription arg;
    arg.setAttribute("type",c->Value());
    for (auto it=c->attributes().cbegin();it!=c->attributes().cend();it++) {
        arg.setAttribute(it->first,it->second);
    }

    if (c->Value() == "Node") {
        auto child_ctx = sofa::simulation::graph::DAGNode::create(NULL,&arg);
        if (child_ctx) {
            ctx->addChild(child_ctx);
            for (unsigned i=0;i<c->childs().size();i++) {
                load_sofa_root(c->childs()[i],child_ctx.get());
            }
        }
    } else {
        auto sofa_object = sofa::core::ObjectFactory::getInstance()->createObject(ctx,&arg);

        if (sofa_object) {
            ctx->addObject(sofa_object);
        }
    }
}

template<>
inline void DataNode<assist::sofaplugin::SofaRoot>::load_object(core::helper::TreeElement::SPtr e) {
    for (auto it=e->attributes().cbegin();it!=e->attributes().cend();it++) {
        if (it->first == "classname") continue;
        else if (it->first == "template") continue;
        else if (it->first == "value") continue;
        else if (it->first == "id") {
            size_t id;
            std::stringstream ss(it->second);
            ss>>id;
            setId(id);
        } else setAttribute(it->first,it->second);
    }

    for (unsigned i=0;i<e->childs().size();i++) {
        core::helper::TreeElement::SPtr child = e->childs()[i];
        load_sofa_root(child,getValue().getRoot().get());
    }
}

static void save_sofa_root(core::helper::TreeElement::SPtr xml, sofa::simulation::Node::SPtr node) {
    for (unsigned i= 0;i<node->object.size(); i++) {
        sofa::core::objectmodel::BaseObject::SPtr sofa_object = node->object[i];
        core::helper::TreeElement::SPtr save_child = core::helper::TreeElement::create(sofa_object->getClassName());

        if (!sofa_object->getTemplateName().empty())
            save_child->setAttribute("template",sofa_object->getTemplateName());

        for (auto it=sofa_object->getDataFields().cbegin();it!=sofa_object->getDataFields().cend();it++) {
            sofa::core::objectmodel::BaseData* data = *it;

            if (! data->isSet()) continue;

            save_child->setAttribute(data->getName(),data->getValueString());
        }

//        std::cout << "OBJ = " << getValue().getRoot()->object[i]->getName() << std::endl;

        xml->insertEndChild(save_child);
    }


    for (unsigned i= 0;i<node->child.size(); i++) {
        sofa::simulation::Node::SPtr sofa_object = node->child[i];
        core::helper::TreeElement::SPtr save_child = core::helper::TreeElement::create("Node");

//        if (!sofa_object->getTemplateName().empty())
//            save_child->setAttribute("template",sofa_object->getTemplateName());

        for (auto it=sofa_object->getDataFields().cbegin();it!=sofa_object->getDataFields().cend();it++) {
            sofa::core::objectmodel::BaseData* data = *it;

            if (! data->isSet()) continue;

            save_child->setAttribute(data->getName(),data->getValueString());
        }

        save_sofa_root(save_child,sofa_object);
////        std::cout << "OBJ = " << getValue().getRoot()->object[i]->getName() << std::endl;

        xml->insertEndChild(save_child);
    }
}

template<>
inline void DataNode<assist::sofaplugin::SofaRoot>::save_object(core::helper::TreeElement::SPtr node) {

    core::helper::TreeElement::SPtr component = core::helper::TreeElement::create("DataNode");
    component->setAttribute("classname", getClassName().c_str());
    component->setAttribute("name", getName());
    component->setAttribute("id",getId());

    save_sofa_root(component,getValue().getRoot());

    node->insertEndChild(component);
}

}
