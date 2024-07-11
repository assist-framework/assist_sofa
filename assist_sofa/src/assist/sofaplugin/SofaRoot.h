#pragma once

#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/objectmodel/BaseContext.h>
#include <sofa/core/objectmodel/Context.h>
#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/ObjectFactory.h>

#include <assist/core/model/Base.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/type/vector.h>

#include <assist/sofaplugin/SofaSimulation.h>
#include <assist/sofaplugin/SofaObject.h>
#include <assist/sofaplugin/SofaNode.h>
#include <assist/core/type/FileName.h>
#include <sofa/core/ExecParams.h>

namespace assist::sofaplugin {

class SofaRoot : public BaseDataSofaContext {
public:
    core::Params<core::Filename> * d_filename;
    core::Params<std::vector<std::string> > * d_sofa_path;
    core::Params<double > * d_dt;

    SofaRoot()
    : d_filename(NULL)
    , d_sofa_path(NULL)
    , d_dt(NULL)
    , m_loaded(NULL)
    , m_owner(NULL) {}

    virtual ~SofaRoot() {
        delete d_filename;
        delete d_sofa_path;
        delete d_dt;

        if (m_owner != NULL) {
            auto obj = m_node->object;
            auto child = m_node->child;
            for (unsigned i=0;i<obj.size();i++) {
                onBeginRemoveObject(m_node.get(),obj[i].get());
            }

            for (unsigned i=0;i<child.size();i++) {
                onBeginRemoveChild(m_node.get(),child[i].get());
            }
        }
    }

    size_t getSofaId() const override {
        return std::hash<std::string>{}(m_node->getName());
    }

    void initOwner(core::DataNode<SofaRoot> * owner) {
        m_owner = owner;

        sofa::core::objectmodel::BaseObjectDescription desc;
        m_node = sofa::simulation::graph::DAGNode::create(NULL,&desc);

        d_filename->addCallback([this]() { load(); });
        d_sofa_path->addCallback([this]() {
            for (unsigned i=0;i<d_sofa_path->getValue().size();i++) {
                std::string path = assist::core::helper::FileRepository::getFullPath(d_sofa_path->getValue()[i]);
                if (path.empty()) {
                    std::cout << "Cannot load scene " << d_sofa_path->getValue()[i] << std::endl;
                    continue;
                }

                sofa::helper::system::DataRepository.addLastPath(path);
            }
        });

        d_dt->addCallback([this](){
            getSofaObject()->setDt(d_dt->getValue());
        });

        owner->d_name.addCallback([this](){
            getSofaObject()->setName(m_node->getName());
        });
    }

    friend void operator<<(const core::DataEvent_Create & init,SofaRoot & v) {
        init.initParam(v.d_filename,"filename", "Filename path to sofa");
        init.initParam(v.d_sofa_path,"sofa_path", "Search path for sofa");
        init.initParam(v.d_dt,(double) 0.01, "dt","Search path for sofa");

        core::DataNode<SofaRoot> * node = dynamic_cast<core::DataNode<SofaRoot>*>(init.getOwner());
        v.initOwner(node);
    }

    friend void operator<<(const core::DataEvent_Init & ,SofaRoot & v) {
        sofa::simulation::node::initRoot(v.getRoot());
    }

    sofa::simulation::Node * getRoot() const override { return m_node.get(); }

    void setRoot(sofa::simulation::Node::SPtr & r) {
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
        std::cout<< "LOAD" << std::endl;
        if (d_filename->getValue().empty()) return;

        std::string scene = assist::core::helper::FileRepository::getFullPath(d_filename->getValue());
        if (scene.empty()) {
            std::cout << "Cannot load scene " << d_filename->getValue() << scene << std::endl;
            return;
        }

        sofa::helper::system::DataRepository.addLastPath(scene);
        sofa::simulation::Node::SPtr root = sofa::simulation::node::load(scene);

        if (root == NULL)
        {
            std::cout << "Error loadling sofa file : " << scene << std::endl;
            return;
        }

//        load_internal_xml();
        setRoot(root);

        for (unsigned i=0;i<m_node->object.size();i++) {
            onEndAddObject(m_node.get(),m_node->object[i].get());
        }

        for (unsigned i=0;i<m_node->child.size();i++) {
            onEndAddChild(m_node.get(),m_node->child[i].get());
        }
    }

    inline void create_object(core::helper::TreeElement::SPtr c,sofa::simulation::Node * ctx) {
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
            auto obj = sofa::core::ObjectFactory::getInstance()->createObject(ctx,&arg);
            if (obj == NULL) {
                std::cerr << "Cannot create sofa Object " << c->Value() << std::endl;
            }
        }
    }

    inline void load_sofa_root(core::helper::TreeElement::SPtr c,sofa::simulation::Node * ctx) {
        if (c->Attribute("id")) {
            size_t id;
            c->getAttribute("id",id);
            std::cout << "id : " << id << std::endl;
            auto node = core::Context::getRootContext()->getNode(id).lock();
            if (node) {

                if (c->Attribute("group")) {
                    size_t groupid;
                    c->getAttribute("group",groupid);
                    node->setGroup(groupid);
                }

                return;
            }
        }

        std::cout << "CREZATE"  << std::endl;
        create_object(c,ctx);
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
//        if (m_loaded == NULL) return;

//        //For the moment we simply copy/past what was loaded (no save of sofa internal XML)
//        for (auto it=m_loaded->attributes().cbegin();it!=m_loaded->attributes().cend();it++) {
//            e->setAttribute(it->first,it->second);
//        }

//        for (unsigned i=0;i<m_loaded->childs().size();i++) {
//            e->insertEndChild(m_loaded->childs()[i]);
//        }

        for (auto it=core::Context::getRootContext()->getNodes().cbegin();it!=core::Context::getRootContext()->getNodes().cend();it++) {
            auto node = it->second;
            if (auto sofa = std::dynamic_pointer_cast<SofaObject>(node)) {
                sofa->save_sofa_connection(e);
            } else if (auto sofa = std::dynamic_pointer_cast<SofaNode>(node)) {
                sofa->save_sofa_connection(e);
            }
        }
    }

    inline void loadXML(core::helper::TreeElement::SPtr e) {
        m_loaded = e;

        for (unsigned i=0;i<e->childs().size();i++) {
            load_sofa_root(e->childs()[i],getRoot());
        }


        for (unsigned i=0;i<m_node->object.size();i++) {
            onEndAddObject(m_node.get(),m_node->object[i].get());
        }

        for (unsigned i=0;i<m_node->child.size();i++) {
            onEndAddChild(m_node.get(),m_node->child[i].get());
        }

        m_node->addListener(this);

//        m_node->init(sofa::core::ExecParams::defaultInstance());

    }

    core::BaseDataContainer * getDataContainer() const { return m_owner; }

    sofa::simulation::Node::SPtr getSofaObject() const { return m_node; }

    core::helper::TreeElement::SPtr getLoadedData(sofa::core::objectmodel::BaseObject * obj) override {
        if (m_loaded == NULL) return NULL;

        for (unsigned i=0;i<m_loaded->childs().size();i++) {
            if (m_loaded->childs()[i]->Value() == obj->getClassName()) {
                if (m_loaded->childs()[i]->Attribute("name") &&
                    m_loaded->childs()[i]->Attribute("name") != obj->getName()) continue;

                return m_loaded->childs()[i];
            }
        }

        return NULL;
    }

    core::helper::TreeElement::SPtr getLoadedData(sofa::core::objectmodel::BaseNode * node) override {
        if (m_loaded == NULL) return NULL;

        for (unsigned i=0;i<m_loaded->childs().size();i++) {
            if (m_loaded->childs()[i]->Value() == "Node") {
                if (m_loaded->childs()[i]->Attribute("name") &&
                    m_loaded->childs()[i]->Attribute("name") != node->getName()) continue;

                return m_loaded->childs()[i];
            }
        }
        return NULL;
    }


private:
    sofa::simulation::Node::SPtr m_node;
    core::helper::TreeElement::SPtr m_loaded;
    core::BaseDataNode * m_owner;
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
