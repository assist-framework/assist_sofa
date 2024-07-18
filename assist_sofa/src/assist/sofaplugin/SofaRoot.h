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



class SofaRoot : public core::GroupNode, public BaseDataSofaContext, public sofa::simulation::MutationListener {
public:

    class SofaRootAccessor {
    public:

        SofaRootAccessor(SofaRoot * r) : m_root(r) {}

        sofa::simulation::Node * getRoot() const { return m_root->getRoot(); }

        inline friend std::ostream& operator<< (std::ostream& out, const SofaRootAccessor& /*t*/) { return out; }

        inline friend std::istream& operator>>(std::istream& in, SofaRootAccessor& /*t*/) { return in; }
    private:
        SofaRoot * m_root;
    };

    core::Params<core::Filename> d_filename;
    core::Params<std::vector<std::string> > d_sofa_path;
    core::Params<double > d_dt;
    core::Params<SofaRootAccessor> d_accessor;

    SofaRoot()
    : d_filename(initParams(&d_filename,"filename","filename to scn sofa"))
    , d_sofa_path(initParams(&d_sofa_path,"sofa_path","External path to search for sofa data"))
    , d_dt(initParams(&d_dt,"dt","Override dt in sofa"))
    , d_accessor(initParams(&d_accessor,SofaRootAccessor(this), "root","Root accessor"))
    , m_loaded(NULL) {
        sofa::core::objectmodel::BaseObjectDescription desc;
        m_node = sofa::simulation::graph::DAGNode::create(NULL,&desc);
        setRoot(m_node);

        d_dt.addCallback([this](){
            getSofaObject()->setDt(d_dt.getValue());
        });

        d_name.addCallback([this](){
            getSofaObject()->setName(m_node->getName());
        });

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
        auto obj = m_node->object;
        auto child = m_node->child;
        for (unsigned i=0;i<obj.size();i++) {
            onBeginRemoveObject(m_node.get(),obj[i].get());
        }

        for (unsigned i=0;i<child.size();i++) {
            onBeginRemoveChild(m_node.get(),child[i].get());
        }
    }

    void onEndAddChild(sofa::simulation::Node */*parent*/, sofa::simulation::Node *child) {
        auto sofa = getAssistNode(child);
        if (sofa) sofa->setAssistContext(this);
    }

    void onEndAddObject(sofa::simulation::Node * /*parent*/, sofa::core::objectmodel::BaseObject * child) {
        auto sofa = getAssistObject(child);
        if (sofa) sofa->setAssistContext(this);
    }

    void onBeginRemoveChild(sofa::simulation::Node */*parent*/, sofa::simulation::Node *child) {
        auto node = getAssistNode(child);
        if (node) node->setAssistContext(NULL);
    }

    void onBeginRemoveObject(sofa::simulation::Node */*parent*/,sofa::core::objectmodel::BaseObject *object) {
        auto obj = getAssistObject(object);
        if (obj) obj->setAssistContext(NULL);
    }

    size_t getSofaId() const override { return getId(); }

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

    void setAssistContext(BaseDataSofaContext*) {
        std::cerr << "You cannot set a partent context to sofa root" << std::endl;
    }

    void load_sofa() {
        std::cout<< "LOAD SOFA" << std::endl;
        if (d_filename.getValue().empty()) return;

        std::string scene = assist::core::helper::FileRepository::getFullPath(d_filename.getValue());
        if (scene.empty()) {
            std::cout << "Cannot load scene " << d_filename.getValue() << scene << std::endl;
            return;
        }

        sofa::helper::system::DataRepository.addLastPath(scene);
        sofa::simulation::Node::SPtr root = sofa::simulation::node::load(scene);

        if (root == NULL)
        {
            std::cout << "Error loadling sofa file : " << scene << std::endl;
            return;
        }

        setRoot(root);
    }

    inline void create_object(core::helper::TreeElement::SPtr c,sofa::simulation::Node * ctx) {
        sofa::core::objectmodel::BaseObjectDescription arg;
        arg.setAttribute("type",c->Value());
        for (auto it=c->attributes().cbegin();it!=c->attributes().cend();it++) {
            arg.setAttribute(it->first,it->second);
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
            auto node = (*it);
            if (auto sofa = std::dynamic_pointer_cast<SofaObject>(node)) {
                sofa->save_sofa_connection(e);
            } else if (auto sofa = std::dynamic_pointer_cast<SofaNode>(node)) {
                sofa->save_sofa_connection(e);
            }
        }
    }

    inline void loadXML(core::helper::TreeElement::SPtr e) {
        for (unsigned i=0;i<e->childs().size();i++) {
            load_sofa_root(e->childs()[i],getRoot());
        }
    }

    sofa::simulation::Node * getSofaObject() const override { return m_node.get(); }

    core::helper::TreeElement::SPtr getLoadedData(sofa::core::objectmodel::BaseObject * obj) {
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

    core::helper::TreeElement::SPtr getLoadedData(sofa::core::objectmodel::BaseNode * node) {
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


    void load_object(core::helper::TreeElement::SPtr node) override {
        m_loaded = node;
        for (auto it=node->attributes().cbegin();it!=node->attributes().cend();it++) {
            if (it->first == "classname") continue;
            else if (it->first == "template") continue;
            else if (it->first == "id") continue;
            else setAttribute(it->first,it->second);
        }

        if (! d_filename.getValue().empty()) {
            load_sofa();
        };

        loadXML(node);


        for (unsigned i=0;i<m_node->object.size();i++) {
            onEndAddObject(m_node.get(),m_node->object[i].get());
        }

        for (unsigned i=0;i<m_node->child.size();i++) {
            onEndAddChild(m_node.get(),m_node->child[i].get());
        }

//        m_node->addListener(this);
//        core::GroupNode::load_object(node);
        sofa::simulation::node::initRoot(getSofaObject());
    }

    void init() {
        sofa::simulation::node::initRoot(getSofaObject());
    }

    void save_object(core::helper::TreeElement::SPtr node) override {
        auto group = core::helper::TreeElement::create(getClassName());

        group->setAttribute("id",getId());

        for (auto itd=getParams().cbegin();itd!=getParams().cend();itd++) {
            (*itd)->save(group);
    //        component->setAttribute(d->getName(), d->getValueString());
        }

//        save_sofa_root(group,getSofaObject());
        saveXML(group);

        node->insertEndChild(group);
    }

private:
    sofa::simulation::Node::SPtr m_node;
    core::helper::TreeElement::SPtr m_loaded;
};

}
