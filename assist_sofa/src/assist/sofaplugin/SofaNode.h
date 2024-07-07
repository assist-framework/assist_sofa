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

class SofaNode : public core::TaskNode, public sofa::core::objectmodel::DDGNode {
public:
    typedef std::shared_ptr<SofaNode> SPtr;

    class PinSofaNode : public assist::core::BaseDataLinkIn {
    public:

       PinSofaNode(const BaseLink::InitLink & init,SofaNode * node)
       : assist::core::BaseDataLinkIn(init)
       , m_internalData(this)
       , m_node(node)
       , m_caster(core::helper::CanCast::create(typeid(BaseDataSofaContext)))
       , m_link(NULL) {
           init.m_owner->registerInputLink(this);
       }

       virtual ~PinSofaNode() {
           if (m_owner)
               m_owner->unregisterInputLink(this);
            delDataInput(NULL);
       }

//       size_t getSofaId() const {
//           if (m_link == NULL) {
//               return (size_t) this;
//           }

//           std::string path = m_node->getSofaObject()->getPathName();
//           std::size_t id = std::hash<std::string>{}(path);
//           return id;
//       }

       void save_connection(core::helper::TreeElement::SPtr root) override {
           if (m_node->isFromSofa()) return;
           assist::core::BaseDataLinkIn::save_connection(root);
       }

       core::BaseDataContainer * getLinked() const {
           if (m_link == NULL) return NULL;
           return m_link->getDataContainer();
       }

       bool canAddInput(BaseConnectable * l) override { return m_caster->canCast(l->getTypeInfo()); }

       bool canAddOutput(BaseConnectable * ) override { return false; }

       void addDataInput(core::BaseDataContainer * l) override {
           if (l==NULL) return;
           if (m_link) {
               if (m_link->getDataContainer() == l) return;
               delDataInput(m_link->getDataContainer());
           }

           BaseDataSofaContext * sofa_pin = NULL;
           m_caster->doCast(typeid(BaseDataSofaContext),(void**)&sofa_pin,(void*)l->getValueVoid());

           if (sofa_pin) {
                sofa::simulation::Node * sofa_ctx = dynamic_cast<sofa::simulation::Node *>(m_node->getSofaObject()->getFirstParent());
                sofa::simulation::Node * pin_ctx = dynamic_cast<sofa::simulation::Node *>(sofa_pin->getRoot());

                if (sofa_ctx != pin_ctx) {
//                   if (sofa_ctx) sofa_ctx->removeChild(m_node->getSofaObject());
                    pin_ctx->addChild(m_node->getSofaObject());
                }

                m_node->releaseReference();
                m_link=sofa_pin;
                m_link->getDataContainer()->addListner(this);
                m_node->updateId();

                m_node->d_context.beginEdit().setLoaded(sofa_pin->getLoadedData(m_node->getSofaObject()));
                m_node->d_context.endEdit();

                if (m_owner) m_owner->notify_connection(this,m_link->getDataContainer());
           }
       }

       void addDataOutput(core::BaseDataContainer * ) override {}

        void delDataInput(core::BaseDataContainer * ) override {
            if (m_link) {
               m_link->getDataContainer()->delListner(this);
               auto root = m_link->getRoot();
               m_link = NULL;

               m_node->takeReference();

               sofa::simulation::Node * parent = dynamic_cast<sofa::simulation::Node *>(m_node->getSofaObject()->getFirstParent());
               if (root == parent)
                    root->removeChild(m_node->getSofaObject());

               m_node->updateId();

               m_node->d_context.beginEdit().setLoaded(NULL);
               m_node->d_context.endEdit();

               if (m_owner) m_owner->notify_disconnection(this,m_link->getDataContainer());
            }
        }

        void delDataOutput(core::BaseDataContainer * ) override {}

        void getInputs(std::vector<BaseConnectable *> & c) const override {
            if (getLinked()) c.push_back(getLinked());
        }

        void getOutputs(std::vector<BaseConnectable *> & ) const {}

        void getDataInputs(std::vector<core::BaseDataContainer *> & c) const override {
            if (getLinked()) c.push_back(getLinked());
        }

        void getDataOutputs(std::vector<core::BaseDataContainer *> & ) const override {}

        bool hasInput() const override { return getLinked(); }

        bool hasOutput() const override { return false; }

        bool isConnected() const { return getLinked()!=NULL; }

        const std::type_info& getTypeInfo() const { return typeid(PinSofaNode);}

        core::InternalDataContainer & internalData() override { return m_internalData; }

        BaseDataSofaContext * getAssistContext() const {
            return m_link;
        }

    private:
        core::InternalDataContainer m_internalData;
        SofaNode * m_node;
        core::helper::CanCast::UPtr m_caster;
        BaseDataSofaContext * m_link;
     };

    class DataSofaNode : public BaseDataSofaContext {
    public:

        DataSofaNode(SofaNode * root)
        : m_root(root)
        , m_shared_loaded(NULL) {}

        sofa::simulation::Node * getRoot() const override { return m_root->getSofaObject(); }

        core::BaseDataContainer * getDataContainer() const override { return &m_root->d_context; }

        size_t getSofaId() const override {
            return m_root->getSofaId();
        }

        core::helper::TreeElement::SPtr getLoadedData(sofa::core::objectmodel::BaseObject * obj) override {
            if (m_shared_loaded == NULL) return NULL;

            for (unsigned i=0;i<m_shared_loaded->childs().size();i++) {
                if (m_shared_loaded->childs()[i]->Value() == obj->getClassName()) {
                    if (m_shared_loaded->childs()[i]->Attribute("name") &&
                        m_shared_loaded->childs()[i]->Attribute("name") != obj->getName()) continue;

                    return m_shared_loaded->childs()[i];
                }
            }

            return NULL;
        }

        core::helper::TreeElement::SPtr getLoadedData(sofa::core::objectmodel::BaseNode * node) override {
            if (m_shared_loaded == NULL) return NULL;

            for (unsigned i=0;i<m_shared_loaded->childs().size();i++) {
                if (m_shared_loaded->childs()[i]->Value() == "Node") {
                    if (m_shared_loaded->childs()[i]->Attribute("name") &&
                        m_shared_loaded->childs()[i]->Attribute("name") != node->getName()) continue;

                    return m_shared_loaded->childs()[i];
                }
            }
            return NULL;
        }

        void setLoaded(core::helper::TreeElement::SPtr l) {
            m_shared_loaded = l;
        }

        void setLoadedName(const std::string & name) const {
            if (m_shared_loaded) {
                m_shared_loaded->setAttribute("name",name.c_str());
            }
        }

    private:
        SofaNode * m_root;
        core::helper::TreeElement::SPtr m_shared_loaded;
    };

public:
    DataOut<DataSofaNode> d_context;
    PinSofaNode d_sofa_object;

    SofaNode(sofa::simulation::Node * root)
    : d_context(initData(&d_context,DataSofaNode(this), "context","root of sofa"))
    , d_sofa_object(initLink(&d_sofa_object,"root","root of sofa"), this)
    , m_deleting(false){
//        bool reference = root->getFirstParent() == NULL;
        bool take_reference = root->getContext() == sofa::core::objectmodel::Context::getDefault();

        m_from_sofa = false;

        if (take_reference) {
            m_sofa_reference = root;
            m_sofa_pointer = NULL;            
        } else {
            m_sofa_reference = NULL;
            m_sofa_pointer = root;
        }

//        std::cout << root->getName() << " is from sofa : " << isFromSofa() << std::endl;
//        std::cout << root->getContext() << " " << root->getContext()->getName() << " default=" << sofa::core::objectmodel::Context::getDefault() << std::endl;

        sofa::core::objectmodel::DDGNode::addInput(&getSofaObject()->name);
//        core::Context::getRootContext()->setId(this,getSofaId());
        setAssistName();

//        std::cout << this->getName() << " is from sofa : " << isFromSofa() << std::endl;

        syncFromSofa();

//        installTask("context_connection", std::bind(&SofaNode::context_connection,this,std::placeholders::_1))
////        .addRequirements(core::TaskRequirement_Connected::create({&d_sofa_object}))
//        .addInputs(core::TaskInput_OnModification::create({&d_sofa_object}))
////        .addInputs(core::TaskInput_OnTaskValidation::create())
//        .addInputs(core::TaskInput_OnDisconnection::create({&d_sofa_object}))
//        .addInputs(core::TaskInput_OnConnection::create({&d_sofa_object}))
//        ;
    }

    void setFromSofa() {
        m_from_sofa = true; // no svae
        updateId();
    }


    inline size_t getSofaId() const {
        if (m_from_sofa) {
            std::size_t id = std::hash<std::string>{}(getSofaObject()->getName());

            if (d_sofa_object.getAssistContext()!=NULL) {
                id += d_sofa_object.getAssistContext()->getSofaId();
            }

            if (core::Context::getRootContext()->isFreeId(id)) return id;
        }

        return core::Context::getRootContext()->getId(this);
    }

//    void context_connection(core::TaskEvent * ) {
//        updateId();
//        if (d_sofa_object.getAssistContext() == NULL) {
//            d_context.beginEdit().setLoaded(NULL);
//            d_context.endEdit();
//        } else {
//            d_context.beginEdit().setLoaded(d_sofa_object.getAssistContext()->getLoadedData(getSofaObject()));
//            d_context.endEdit();
//        }
//    }

//    SofaNode(sofa::simulation::Node * root)
//    : d_context(initData(&d_context,DataSofaNode(this), "context","root of sofa"))
//    , d_sofa_object(initLink(&d_sofa_object,"root","root of sofa"), this)
//    , m_deleting(false)
//    , m_from_sofa(true) {
//        m_sofa_reference = NULL;
//        m_sofa_pointer = root;

//        sofa::core::objectmodel::DDGNode::addInput(&m_sofa_pointer->name);
//        setId(d_sofa_object.getSofaId());
//        setAssistName();

//        syncFromSofa();
//    }

    virtual ~SofaNode() {
        m_deleting = true; // start delete from assist

        auto context = &d_context.beginEdit();

        auto obj = getSofaObject()->object;
        auto child = getSofaObject()->child;

        for (unsigned i=0;i<obj.size();i++) {
            context->onBeginRemoveObject(getSofaObject(),obj[i].get());
        }

        for (unsigned i=0;i<child.size();i++) {
            context->onBeginRemoveChild(getSofaObject(),child[i].get());
        }

        d_context.endEdit();
    }

    /// Notify links that the DGNode has been modified
    void notifyEndEdit() override {
        setAssistName();
        updateId();
    }

     SofaNode::SPtr getAssistNode(sofa::simulation::Node *child) {
         auto * ctx = assist::core::Context::getRootContext();
         for (auto it=ctx->getTasks().cbegin();it!=ctx->getTasks().cend();it++) {
             if (SofaNode::SPtr sofa = std::dynamic_pointer_cast<SofaNode>(*it)) {
                 if (sofa->getSofaObject() == child) {
                     return sofa;
                 }
             }
         }
         return NULL;
     }

     SofaObject::SPtr getAssistNode(sofa::core::objectmodel::BaseObject * child) {
         core::Context * ctx = core::Context::getRootContext();
         for (auto it=ctx->getTasks().cbegin();it!=ctx->getTasks().cend();it++) {
             if (SofaObject::SPtr sofa = std::dynamic_pointer_cast<SofaObject>(*it)) {
                 if (sofa->getSofaObject() == child) {
                     return sofa;
                 }
             }
         }
         return NULL;
     }

    void updateId() {
        if (m_from_sofa) {
            core::Context::getRootContext()->setId(this,getSofaId());
//            d_context.endEdit();
        }

         auto obj = getSofaObject()->object;
         auto child = getSofaObject()->child;

         for (unsigned i=0;i<obj.size();i++) {
             auto s = getAssistNode(obj[i].get());
             if (s!=NULL) s->updateId();
         }

         for (unsigned i=0;i<child.size();i++) {
             auto s = getAssistNode(child[i].get());
             if (s!=NULL) s->updateId();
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
        for (auto it=node->attributes().cbegin();it!=node->attributes().cend();it++) {
            if (it->first == "classname") continue;
            else if (it->first == "template") continue;
            else if (it->first == "id") continue;
            else setAttribute(it->first,it->second);
        }
    }

    inline void save_object(core::helper::TreeElement::SPtr component) override {
        if (isFromSofa()) return;
        core::TaskNode::save_object(component);
    }

//    inline void save_connection(core::helper::TreeElement::SPtr component) override {
//        if (isFromSofa()) return;
//        core::TaskNode::save_connection(component);
//    }

    sofa::simulation::Node * getSofaObject() const {
        if (m_sofa_pointer) return m_sofa_pointer;
        return m_sofa_reference.get();
    }

    bool isFromSofa() { return m_from_sofa; }


    void save_sofa_connection(core::helper::TreeElement::SPtr node) {
        assist::core::helper::TreeElement::SPtr component = assist::core::helper::TreeElement::create(getClassName());

        if (getGroupId()!=0) {
            component->setAttribute("group",getGroupId());
        }

//        //Do output links
//        for (auto itd=getParams().cbegin();itd!=getParams().cend();itd++) {
//            auto d = (*itd);
//            if (d->getName() == "name") continue;
//            d->save(component);
//            d->save_connection(component);
//        }

//        //Do input links
//        for (auto itd=getInputLinks().cbegin();itd!=getInputLinks().cend();itd++) {
//            auto d = (*itd);
//            d->save_connection(component);
//        }

//        //Do output links
//        for (auto itd=getOutputLinks().cbegin();itd!=getOutputLinks().cend();itd++) {
//            auto d = (*itd);
//            d->save_connection(component);
//        }

//        //Do output links
//        for (auto itd=getInOutputLinks().cbegin();itd!=getInOutputLinks().cend();itd++) {
//            auto d = (*itd);
//            d->save_connection(component);
//        }

//        //Do output links
//        for (auto itd=getDataListInput().cbegin();itd!=getDataListInput().cend();itd++) {
//            auto d = (*itd);
//            d->save_connection(component);
//        }

//        //Do output links
//        for (auto itd=getInputSignals().cbegin();itd!=getInputSignals().cend();itd++) {
//            auto d = (*itd);
//            d->save_connection(component);
//        }

//        //Do output links
//        for (auto itd=getOutputSignals().cbegin();itd!=getOutputSignals().cend();itd++) {
//            auto d = (*itd);
//            d->save_connection(component);
//        }

        if (component->childs().size() || component->attributes().size()) {
            component->setAttribute("id",getId());
            node->insertEndChild(component);
        }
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

    void setAssistName() {
//        if(m_sofa_pointer) d_name.setValue(std::string("* ") + m_sofa_pointer->getName());
//        else d_name.setValue(std::string("= ") + m_sofa_reference->getName());
        d_name.setValue(getSofaObject()->getName());

        d_context.getValue().setLoadedName(this->getName());
    }

    void syncFromSofa() {
        auto context = &d_context.beginEdit();
        getSofaObject()->addListener(context);

        for (unsigned i=0;i<getSofaObject()->object.size();i++) {
            context->onEndAddObject(getSofaObject(),getSofaObject()->object[i].get());
        }

        for (unsigned i=0;i<getSofaObject()->child.size();i++) {
            context->onEndAddChild(getSofaObject(),getSofaObject()->child[i].get());
        }

        d_context.endEdit();
    }

};

}
