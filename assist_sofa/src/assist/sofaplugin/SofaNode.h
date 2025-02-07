#pragma once

#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/objectmodel/BaseContext.h>
#include <sofa/core/objectmodel/Context.h>
#include <sofa/core/objectmodel/DataCallback.h>

#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/Context.h>
#include <assist/core/factory/TaskFactory.h>

#include <assist/sofaplugin/SofaSimulation.h>
#include <assist/sofaplugin/SofaObject.h>

namespace assist::sofaplugin {

class SofaNode : public core::GroupNode, public BaseDataSofaContext, public sofa::core::objectmodel::DDGNode, public sofa::simulation::MutationListener {
public:
    typedef std::shared_ptr<SofaNode> SPtr;

    SofaNode(sofa::simulation::Node * root)
    : GroupNode() {
        bool take_reference = root->getContext() == sofa::core::objectmodel::Context::getDefault();

        m_from_sofa = false;
        m_deleting = false;

        if (take_reference) {
            m_sofa_reference = root;
            m_sofa_pointer = NULL;            
        } else {
            m_sofa_reference = NULL;
            m_sofa_pointer = root;
        }

        sofa::core::objectmodel::DDGNode::addInput(&getSofaObject()->name);
//        setAssistName();
//        syncFromSofa();

        root->addListener(this);
    }

    core::BaseNode * getAssistNode() { return this; }

    void onEndAddChild(sofa::simulation::Node */*parent*/, sofa::simulation::Node *child) override {
        // auto sofa = BaseDataSofaContext::getAssistNode(child);
        // if (sofa) sofa->setAssistContext(this);
    }

    void onEndAddObject(sofa::simulation::Node * /*parent*/, sofa::core::objectmodel::BaseObject * child) override {
        // auto sofa = BaseDataSofaContext::getAssistObject(child);
        // if (sofa) sofa->setAssistContext(this);
    }

    void onBeginRemoveChild(sofa::simulation::Node */*parent*/, sofa::simulation::Node *child) override {
        // auto node = BaseDataSofaContext::getAssistNode(child);
        // if (node) node->setAssistContext(NULL);
    }

    void onBeginRemoveObject(sofa::simulation::Node */*parent*/,sofa::core::objectmodel::BaseObject *object) override {
        // auto obj = BaseDataSofaContext::getAssistObject(object);
        // if (obj) obj->setAssistContext(NULL);
    }

    void setFromSofa() {
        m_from_sofa = true; // no svae
        updateId();
    }

    sofa::simulation::Node * getRoot() const override {
        return getSofaObject();
    }

    size_t getSofaId() const override {
        if (m_from_sofa) {
            std::size_t id = std::hash<std::string>{}(getSofaObject()->getName());

            if (auto ctx = BaseDataSofaContext::getAssistContext(getSofaObject()->getFirstParent()))
                id += ctx->getSofaId();

            if (core::Context::getRootContext()->isFreeId(id)) return id;
        }

        return core::GroupNode::getId();
    }

    void setAssistContext(BaseDataSofaContext * ctx) override {
        if (ctx) setGroup(ctx->getSofaId());
        else setGroup(0);
    }

    virtual ~SofaNode() {
        if (m_deleting) return;
        m_deleting = true; // start delete from assist

//        auto obj = getSofaObject()->object;
//        auto child = getSofaObject()->child;

//        for (unsigned i=0;i<obj.size();i++) {
//            onBeginRemoveObject(getSofaObject(),obj[i].get());
//        }

//        for (unsigned i=0;i<child.size();i++) {
//            onBeginRemoveChild(getSofaObject(),child[i].get());
//        }
    }

    /// Notify links that the DGNode has been modified
    void notifyEndEdit() override {
        setAssistName();
    }

    void updateId() {
//        if (m_from_sofa) {
        core::Context::getRootContext()->setId(this,getSofaId());
//        }

        auto obj = getSofaObject()->object;
        for (unsigned i=0;i<obj.size();i++) {
            auto s = BaseDataSofaContext::getAssistObject(obj[i].get());
            if (s!=NULL) s->setAssistContext(this);
        }

        auto child = getSofaObject()->child;
        for (unsigned i=0;i<child.size();i++) {
            auto s = BaseDataSofaContext::getAssistNode(child[i].get());
            if (s!=NULL) s->setAssistContext(this);
        }
    }

    //Should never happen
    void update() override { std::cout << "UPDATE IS CALLED in SofaObject" << std::endl; }

    //This function will be called when sofa delete the component
    void doDelInput(DDGNode* n) override {
        sofa::core::objectmodel::DDGNode::doDelInput(n);

        //We need to check that it was not initiated by assist
        if (m_deleting) return;
        if (n == &getSofaObject()->name) {
            core::Context::getRootContext()->delNode(this);
        }
    }

    inline void load_object(core::helper::TreeElement::SPtr node) override{
        m_loaded = node;
        for (auto it=node->attributes().cbegin();it!=node->attributes().cend();it++) {
            if (it->first == "classname") continue;
            else if (it->first == "template") continue;
            else if (it->first == "id") continue;
            else setAttribute(it->first,it->second);
        }
    }

    inline void save_object(core::helper::TreeElement::SPtr node) override {
//        if (isFromSofa()) return;
//        core::GroupNode::save_object(component);

        assist::core::helper::TreeElement::SPtr component = assist::core::helper::TreeElement::create(getClassName());

        if (getAssistContext() == NULL && getGroupId()!=0) {
            component->setAttribute("group",getGroupId());
        }

//        for (auto itd=getParams().cbegin();itd!=getParams().cend();itd++) {
//            (*itd)->save(component);
//        }

        if (!isFromSofa() || component->childs().size() || component->attributes().size()) {
            for (auto it=core::Context::getRootContext()->getNodes().cbegin();it!=core::Context::getRootContext()->getNodes().cend();it++) {
                if ((*it)->getGroupId() != getId()) continue;
                (*it)->save_object(component);
            }

            component->setAttribute("id",getId());
            node->insertEndChild(component);
        } else {
            for (auto it=core::Context::getRootContext()->getNodes().cbegin();it!=core::Context::getRootContext()->getNodes().cend();it++) {
                if ((*it)->getGroupId() != getId()) continue;
                (*it)->save_object(node);
            }
        }
    }

    sofa::simulation::Node * getSofaObject() const {
        if (m_sofa_pointer) return m_sofa_pointer;
        return m_sofa_reference.get();
    }

    bool isFromSofa() { return m_from_sofa; }

    BaseDataSofaContext * getAssistContext() const {
        if (getSofaObject()->getFirstParent()==NULL) return NULL;
        else return BaseDataSofaContext::getAssistContext(getSofaObject()->getFirstParent());
    }

//    void save_sofa_connection(core::helper::TreeElement::SPtr node) {
//        assist::core::helper::TreeElement::SPtr component = assist::core::helper::TreeElement::create(getClassName());

//        if (getAssistContext() == NULL && getGroupId()!=0) {
//            component->setAttribute("group",getGroupId());
//        }

//        if (component->childs().size() || component->attributes().size()) {
//            component->setAttribute("id",getId());
//            node->insertEndChild(component);
//        }
//    }

    void setGroup(size_t g) override {
        if (g == getGroupId()) return;

        GroupNode::setGroup(g);

        auto parent = core::Context::getRootContext()->getNode(g).lock();
        if (parent) {
            if (auto ctx = dynamic_cast<BaseDataSofaContext*>(parent.get())) {
                sofa::simulation::Node * sofa_ctx = dynamic_cast<sofa::simulation::Node *>(ctx->getRoot());
                sofa::simulation::Node * pin_ctx = dynamic_cast<sofa::simulation::Node *>(getSofaObject()->getFirstParent());
                if (sofa_ctx != pin_ctx) {
                    sofa_ctx->addChild(getSofaObject());
                    releaseReference();
                }
                return;
            }
        }
        if (auto root = getSofaObject()->getFirstParent()) {
            takeReference();
            root->removeChild(getSofaObject());
        }
        notifyEndEdit();
    }

    void setAssistName() {
//        if(m_sofa_pointer) d_name.setValue(std::string("* ") + m_sofa_pointer->getName());
//        else d_name.setValue(std::string("= ") + m_sofa_reference->getName());
        d_name.setValue(getSofaObject()->getName());
        updateId();
//        d_context.getValue().setLoadedName(this->getName());
    }

private:
    sofa::simulation::Node::SPtr m_sofa_reference;
    sofa::simulation::Node * m_sofa_pointer;
    bool m_deleting,m_from_sofa;


    void releaseReference() {
        if (m_sofa_pointer) return;

        m_sofa_pointer = m_sofa_reference.get();
        m_sofa_reference = NULL;

        setAssistName();
    }

    void takeReference() {
        if (m_sofa_pointer == NULL) return;

        m_sofa_reference = m_sofa_pointer;
        m_sofa_pointer = NULL;

        setAssistName();
    }


//    void syncFromSofa() {
////        auto context = &d_context.beginEdit();


//        for (unsigned i=0;i<getSofaObject()->object.size();i++) {
//            onEndAddObject(getSofaObject(),getSofaObject()->object[i].get());
//        }

//        for (unsigned i=0;i<getSofaObject()->child.size();i++) {
//            onEndAddChild(getSofaObject(),getSofaObject()->child[i].get());
//        }

////        d_context.endEdit();
//    }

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

private:
    core::helper::TreeElement::SPtr m_loaded;
};

}
