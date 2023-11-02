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
#include <assist/core/type/FileName.h>
#include <assist/core/type/vector.h>

namespace assist::sofaplugin {

class SofaRoot : public BaseDataSofaContext, public sofa::simulation::MutationListener {
public:
    inline friend std::istream& operator >> ( std::istream& in, SofaRoot& ) { return in; }

    inline friend std::ostream& operator << ( std::ostream& out, const SofaRoot& ) { return out; }

    core::Params<core::Filename> d_filename;
    core::Params<std::vector<std::string> > d_sofa_path;

    SofaRoot()
    : d_filename(initParams(&d_filename,"filename", "Filename path to sofa"))
    , d_sofa_path(initParams(&d_sofa_path,"sofa_path", "Search path for sofa"))
    , m_loaded(NULL) {
        sofa::core::objectmodel::BaseObjectDescription desc;
        auto node = sofa::simulation::graph::DAGNode::create(NULL,&desc);
        setRoot(node);

        d_filename.addCallback([this]() { load(); });
        d_sofa_path.addCallback([this]() {
            for (unsigned i=0;i<d_sofa_path.getValue().size();i++) {
                std::string path = assist::core::helper::FileRepository::getFullPath(d_sofa_path.getValue()[i]);
                if (path.empty()) {
                    std::cout << "Cannot load scene " << d_sofa_path.getValue()[i] << std::endl;
                    continue;
                }

                sofa::helper::system::DataRepository.addLastPath(path);
            }
        });
    }

    virtual ~SofaRoot() {
        auto vec = m_node->getNodeObjects();
        for (unsigned i=0;i<vec.size();i++) {
            m_node->removeObject(vec[i]);
        }
    }

    friend void operator<<(const core::DataEvent_Create & init,SofaRoot & v) {
        core::BaseDataNode * node = init.getOwner();
        v.d_filename.setOwner(node);
        v.d_sofa_path.setOwner(node);

        if (core::DataNode<SofaRoot> * dn = dynamic_cast<core::DataNode<SofaRoot>*>(node)) {
            v.m_node->setName(node->getName());
            dn->d_name.addCallback([v,node]() {
                v.m_node->setName(node->getName());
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

    void load() {
        if (d_filename.getValue().empty()) return;

        sofa::simulation::Simulation * simu = sofa::simulation::getSimulation();

        std::string scene = assist::core::helper::FileRepository::getFullPath(d_filename.getValue());
        if (scene.empty()) {
            std::cout << "Cannot load scene " << d_filename.getValue() << scene << std::endl;
            return;
        }

        sofa::helper::system::DataRepository.addLastPath(scene);
        sofa::simulation::Node::SPtr root = simu->load(scene);

        if (root == NULL)
        {
            std::cout << "Error loadling sofa file : " << scene << std::endl;
            return;
        }

//        load_internal_xml();
        setRoot(root);
    }

    inline void load_sofa_root(core::helper::TreeElement::SPtr c,sofa::simulation::Node * ctx) {
        sofa::core::objectmodel::BaseObjectDescription arg;
        arg.setAttribute("type",c->Value());
        for (auto it=c->attributes().cbegin();it!=c->attributes().cend();it++) {
            arg.setAttribute(it->first,it->second);
        }

        if (! c->Attribute("name")) {
            arg.setAttribute("name",core::ClassEntry::getDefaultName(c->Value()));
        }

        if (c->Value() == "Node") {
            auto child_ctx = sofa::simulation::graph::DAGNode::create(NULL,&arg);
            if (! child_ctx) return;

            ctx->addChild(child_ctx);
            for (unsigned i=0;i<c->childs().size();i++)
                load_sofa_root(c->childs()[i],child_ctx.get());
        } else {
            sofa::core::ObjectFactory::getInstance()->createObject(ctx,&arg);
        }
    }


    inline void save_sofa_root(core::helper::TreeElement::SPtr xml, sofa::simulation::Node::SPtr node) {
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

            for (auto it=sofa_object->getDataFields().cbegin();it!=sofa_object->getDataFields().cend();it++) {
                sofa::core::objectmodel::BaseData* data = *it;

                if (! data->isSet()) continue;

                save_child->setAttribute(data->getName(),data->getValueString());
            }

            save_sofa_root(save_child,sofa_object);

            xml->insertEndChild(save_child);
        }
    }

    inline void saveXML(core::helper::TreeElement::SPtr e) const {
        if (m_loaded == NULL) return;

        //For the moment we simply copy/past what was loaded (no save of sofa internal XML)
        for (auto it=m_loaded->attributes().cbegin();it!=m_loaded->attributes().cend();it++) {
            e->setAttribute(it->first,it->second);
        }

        for (unsigned i=0;i<m_loaded->childs().size();i++) {
            e->insertEndChild(m_loaded->childs()[i]);
        }
    }

    inline void loadXML(core::helper::TreeElement::SPtr e) {
        for (unsigned i=0;i<e->childs().size();i++)
            load_sofa_root(e->childs()[i],getRoot().get());

        m_loaded = e;
    }

private:
    sofa::simulation::Node::SPtr m_node;
    core::helper::TreeElement::SPtr m_loaded;
};

}

namespace assist::core {

template<>
inline void DataNode<sofaplugin::SofaRoot>::load_value(helper::TreeElement::SPtr e) {
    beginEdit().loadXML(e);
    endEdit();
}

template<>
inline void DataNode<sofaplugin::SofaRoot>::save_value(helper::TreeElement::SPtr e) {
    getValue().saveXML(e);
}

}
