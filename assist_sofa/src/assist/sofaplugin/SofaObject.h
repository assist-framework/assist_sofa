#pragma once

#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/objectmodel/BaseContext.h>
#include <sofa/core/objectmodel/Context.h>
#include <assist/core/model/links/Params.h>

#include <assist/core/Context.h>
#include <assist/sofaplugin/SofaSimulation.h>
#include <assist/sofaplugin/SofaDataWrapper.h>

namespace assist::sofaplugin {

class SofaObject : public core::TaskNode, public sofa::core::objectmodel::DDGNode {
private:
    sofa::core::objectmodel::BaseObject::SPtr m_sofa_reference;
    sofa::core::objectmodel::BaseObject* m_sofa_pointer;

public:
    typedef std::shared_ptr<SofaObject> SPtr;
    typedef std::weak_ptr<SofaObject> WPtr;

    class PinSofaObject : public assist::core::BaseDataLinkIn {
    public:

        PinSofaObject(const BaseLink::InitLink & init,SofaObject * obj)
        : assist::core::BaseDataLinkIn(init)
        , m_internalData(this)
        , m_object(obj)
        , m_caster(core::helper::CanCast::create(typeid(BaseDataSofaContext)))
        , m_link(NULL)
        {
            init.m_owner->registerInputLink(this);
        }

        virtual ~PinSofaObject() {
            delDataInput(NULL);

            if (m_owner)
                m_owner->unregisterInputLink(this);
        }

        size_t getSofaId() const {
            if (m_link == NULL) {
                return (size_t) this;
            }

            std::size_t id = std::hash<std::string>{}(m_object->getName()) + m_link->getSofaId();
            return id;
        }

        void save_connection(core::helper::TreeElement::SPtr root) {
            if (m_object->isFromSofa()) return;
            assist::core::BaseDataLinkIn::save_connection(root);
        }

        core::BaseDataContainer * getLinked() const {
            if (m_link == NULL) return NULL;
            return m_link->getDataContainer();
        }


        bool canAddInput(BaseConnectable * l) { return m_caster->canCast(l->getTypeInfo()); }

        bool canAddOutput(BaseConnectable * ) { return false; }

        void addDataInput(core::BaseDataContainer * l) override {
            if (l==NULL) return;
            if (m_link) {
                if (m_link->getDataContainer() == l) return;
                delDataInput(m_link->getDataContainer());
            }

            BaseDataSofaContext * sofa_pin = NULL;
            m_caster->doCast(typeid(BaseDataSofaContext),(void**)&sofa_pin,(void*)l->getValueVoid());

            if (sofa_pin) {
                l->addListner(this);

                sofa::simulation::Node * sofa_ctx = dynamic_cast<sofa::simulation::Node *>(m_object->getSofaObject()->getContext());
                sofa::simulation::Node * pin_ctx = dynamic_cast<sofa::simulation::Node *>(sofa_pin->getRoot());
                if (sofa_ctx != pin_ctx) {
//                    if (sofa_ctx) sofa_ctx->removeObject(m_object->getSofaObject());
                    pin_ctx->addObject(m_object->getSofaObject());
                }

                m_object->releaseReference();
                m_link=sofa_pin;
                m_link->getDataContainer()->addListner(this);
                m_object->updateId();

                m_object->m_shared_loaded = sofa_pin->getLoadedData(m_object->getSofaObject());

                if (m_owner) m_owner->notify_connection(this,m_link->getDataContainer());
            }
        }

        void addDataOutput(core::BaseDataContainer * ) override {}

        void delDataInput(core::BaseDataContainer * ) override {
            if (m_link) {
                auto root = m_link->getRoot();
                m_link->getDataContainer()->delListner(this);
                if (m_owner) m_owner->notify_disconnection(this,m_link->getDataContainer());
                m_link = NULL;

                m_object->takeReference();
                if (root == m_object->getSofaObject()->getContext())
                    root->removeObject(m_object->getSofaObject());

                m_object->updateId();

                m_object->m_shared_loaded = NULL;
            }
        }

        void getInputs(std::vector<BaseConnectable *> & c) const override {
            if (getLinked()) c.push_back(getLinked());
        }

        void getOutputs(std::vector<BaseConnectable *> & ) const override {}

        void getDataInputs(std::vector<core::BaseDataContainer *> & c) const override {
            if (getLinked()) c.push_back(getLinked());
        }

        void getDataOutputs(std::vector<core::BaseDataContainer *> & ) const override {}

        bool hasInput() const override { return getLinked() != NULL; }

        bool hasOutput() const override { return false; }

        void delDataOutput(core::BaseDataContainer * ) override {}

        bool isConnected() const { return getLinked()!=NULL; }

        void notify_deleted(BaseConnectable * l) override {
            delInput(l);
            delOutput(l);
        }

        const std::type_info& getTypeInfo() const { return typeid(PinSofaObject);}

        core::InternalDataContainer & internalData() override { return m_internalData; }

        sofa::simulation::Node * getSofaContext() const {
            if (m_link) return m_link->getRoot();
            return NULL;
        }

        BaseDataSofaContext * getAssistContext() const {
            return m_link;
        }

    private:
        core::InternalDataContainer m_internalData;
        SofaObject * m_object;
        core::helper::CanCast::UPtr m_caster;
        BaseDataSofaContext * m_link;
    };

    PinSofaObject d_sofa_object;

    SofaObject(sofa::core::objectmodel::BaseObject * obj)
    : TaskNode()
    , d_sofa_object(initLink(&d_sofa_object,"root","root of sofa"), this)
    , m_deleting(false)    
    , m_shared_loaded(NULL) {
        bool take_reference = obj->getContext() == sofa::core::objectmodel::Context::getDefault();

        m_from_sofa = false;
        if (take_reference) {
            m_sofa_reference = obj;
            m_sofa_pointer = NULL;
        } else {
            m_sofa_reference = NULL;
            m_sofa_pointer = obj;
//            m_from_sofa = true;
        }

//        std::cout << obj->getClassName() << " is from sofa : " << isFromSofa() << std::endl;
//        std::cout << obj->getContext() << " " << obj->getContext()->getName() << " default=" << sofa::core::objectmodel::Context::getDefault() << std::endl;
//        core::helper::BackTrace::dump();

        setAssistName(obj);
        sofa::core::objectmodel::DDGNode::addInput(&obj->name);

//        installTask("context_connection", std::bind(&SofaObject::context_connection,this,std::placeholders::_1))
////        .addRequirements(core::TaskRequirement_Connected::create({&d_sofa_object}))
////        .addInputs(core::TaskInput_OnModification::create({&d_sofa_object}))
////        .addInputs(core::TaskInput_OnTaskValidation::create())
//        .addInputs(core::TaskInput_OnModification::create({&d_sofa_object}))
////        .addInputs(core::TaskInput_OnTaskValidation::create())
//        .addInputs(core::TaskInput_OnDisconnection::create({&d_sofa_object}))
//        .addInputs(core::TaskInput_OnConnection::create({&d_sofa_object}))
//        ;

        for (auto it=getSofaObject()->getDataFields().cbegin();it!=getSofaObject()->getDataFields().cend();it++) {
            auto data = *it;
            if (data->getName() == "name") continue;
            if (data->getName() == "printLog") continue;
            addParams(data);
        }
    }

//    void context_connection(core::TaskEvent * ) {
//        if (d_sofa_object.getAssistContext() == NULL) {
//            m_shared_loaded = NULL;
//        } else {
//            m_shared_loaded = d_sofa_object.getAssistContext()->getLoadedData(getSofaObject());
//            if (m_shared_loaded) {
//                m_shared_loaded->setAttribute("name",this->getName());
//            }
//        }
//        updateId();
//    }

    void setFromSofa() {
        m_from_sofa = true; // no svae
        updateId();
    }

    virtual ~SofaObject() {
        m_deleting = true; // start delete from assist
    }

//    //Creation from sofa
//    SofaObject(sofa::core::objectmodel::BaseObject* obj)
//    : d_sofa_object(initLink(&d_sofa_object,"root","root of sofa"), this)
//    , m_deleting(false)
//    , m_from_sofa(true) {
//        m_sofa_reference = NULL;
//        m_sofa_pointer = obj;

//        sofa::core::objectmodel::DDGNode::addInput(&m_sofa_pointer->name);
//        setId(d_sofa_object.getSofaId());
//        setAssistName();
//    }

    inline size_t getSofaId() const {
        if (m_from_sofa){
            std::size_t id = std::hash<std::string>{}(getSofaObject()->getName());
            if (d_sofa_object.getAssistContext()!=NULL)
                id += d_sofa_object.getAssistContext()->getSofaId();

            if (core::Context::getRootContext()->isFreeId(id)) return id;
        }
        return core::Context::getRootContext()->getId(this);
    }

    /// Notify links that the DGNode has been modified
    void notifyEndEdit() override {
        setAssistName(getSofaObject());
        updateId();
    }

    void updateId() {
        if (m_from_sofa)
            core::Context::getRootContext()->setId(this,getSofaId());
    }

    //Should never happen
    void update() override { std::cout << "UPDATE IS CALLED in SofaObject" << std::endl; }

    //This function will be called when sofa delete the component
    void doDelInput(DDGNode* n) override {
        sofa::core::objectmodel::DDGNode::doDelInput(n);

        //We need to check that it was not initiated by assist
        if (m_deleting) return;
        if (n == &getSofaObject()->name) {
            //If it was deleted in sofa we delete it in assist
            core::Context::getRootContext()->delNode(this);
        }
    }

    sofa::core::objectmodel::BaseObject * getSofaObject() const {
        if (m_sofa_pointer) return m_sofa_pointer;
        return m_sofa_reference.get();
    }

//    SofaLink::SPtr addLink(const std::string & name) {
//        for (auto it=m_sofa_link.cbegin();it!=m_sofa_link.cend();it++) {
//            if ((*it)->getName()==name) return *it;
//        }

//        sofa::core::objectmodel::BaseLink * link = getSofaLink(name);
//        if (link == NULL) {
//            serr << "Cannot create link with name " << name << sendl;
//            return NULL;
//        }
//        core::BaseParameter::BaseInitParams initParam(link->getName(), link->getHelp(), this);
//        SofaLink::SPtr param(new SofaLink(initParam,link));
//        m_sofa_link.insert(param);

//        return param;
//    }

    void addParams(sofa::core::objectmodel::BaseData * data) {
        SofaDataOut::SPtr dataout(new SofaDataOut(this,data));
        m_assist_params.insert(dataout);
    }

//    SofaDataOut::SPtr addDataout(const std::string & name) {
//        for (auto it=m_assist_dataout.cbegin();it!=m_assist_dataout.cend();it++) {
//            if ((*it)->getName()==name) return *it;
//        }
//        sofa::core::objectmodel::BaseData * data = getSofaData(name);
//        if (data == NULL) {
//            serr << "Cannot create data with name " << name << sendl;
//            return NULL;
//        }
//        core::BaseParameter::BaseInitParams initLink(data->getName(), data->getHelp(), this);
//        SofaDataOut::SPtr dataout(new SofaDataOut(initLink,data));
//        m_assist_dataout.insert(dataout);

//        return dataout;
//    }

//    SofaDataLinkIn::SPtr addLinkin(const std::string & name) {
//        for (auto it=m_assist_linkin.cbegin();it!=m_assist_linkin.cend();it++) {
//            if ((*it)->getName()==name) return *it;
//        }
//        sofa::core::objectmodel::BaseData * data = getSofaData(name);
//        if (data == NULL) {
//            serr << "Cannot create data with name " << name << sendl;
//            return NULL;
//        }
//        core::BaseLink::InitLink initLink(data->getName(), data->getHelp(), this);
//        SofaDataLinkIn::SPtr datain(new SofaDataLinkIn(this,initLink,data));
//        m_assist_linkin.insert(datain);
//        return datain;
//    }

    sofa::core::objectmodel::BaseData * getSofaData(const std::string & name) {
        for (auto it=getSofaObject()->getDataFields().cbegin();it!=getSofaObject()->getDataFields().cend();it++) {
            sofa::core::objectmodel::BaseData * data = (*it);

            if (data->getName() == name) return data;
        }
        return NULL;
    }

    sofa::core::objectmodel::BaseLink * getSofaLink(const std::string & name) {
        for (auto it=getSofaObject()->getLinks().cbegin();it!=getSofaObject()->getLinks().cend();it++) {
            sofa::core::objectmodel::BaseLink * link = (*it);

            if (link->getName() == name) return link;
        }
        return NULL;
    }

    void setAttribute(const std::string & name, const std::string & value) override {
        for (auto it = getParams().cbegin(); it != getParams().cend(); it++) {
            auto data = *it;

            if (data->getName() == name) {
                data->setValueString(value.c_str());
                return;
            }
        }

        if (setSofaParam(name,value)) return;
//        if (setSofaLink(name,value)) return;

//        serr << "Error data = '" << name << "' does not exist nor in sofa nor in assist" << sendl;
    }


//    core::BaseDataLinkIn::WPtr getInputLink(const std::string & name) override {
//        auto assist_link = TaskNode::getInputLink(name);
//        if (assist_link.lock()) return assist_link;
//        return addLinkin(name);
//    }

//    core::BaseParameter::WPtr getParam(const std::string & name) override {
//        auto assist_link = TaskNode::getParam(name);
//        if (assist_link.lock()) return assist_link;
//        return addDataout(name);
//    }

    bool setSofaParam(const std::string & name, const std::string & value) {
        //If it's not a known parameter seach in sofa
        auto * data = getSofaData(name);
        if (data == NULL) return false;

        data->read(value);
        return true;
    }

//    bool setSofaLink(const std::string & name, const std::string & value) {
//        //If it's not a known parameter seach in sofa
//        auto * data = getSofaData(name);
//        if (data == NULL) return false;

//        SofaLink::SPtr link = addLink(name);
//        if (link) {
//            link->setValueString(value.c_str());
//            return true;
//        }
//        return false;
//    }

//    bool containsLink(const std::string & str) const {
//        for (auto it=m_sofa_link.cbegin();it!=m_sofa_link.cend();it++) {
//            if ((*it)->getName() == str) return true;
//        }
//        return false;
//    }

//    bool containsDataout(const std::string & str) const {
//        for (auto it=m_assist_dataout.cbegin();it!=m_assist_dataout.cend();it++) {
//            if ((*it)->getName() == str) return true;
//        }
//        return false;
//    }

//    bool containsLinkin(const std::string & str) const {
//        for (auto it=m_assist_linkin.cbegin();it!=m_assist_linkin.cend();it++) {
//            if ((*it)->getName() == str) return true;
//        }
//        return false;
//    }

//    void delLink(const std::string & name) {
//        for (auto it=m_sofa_link.cbegin();it!=m_sofa_link.cend();it++) {
//            if ((*it)->getName() == name) {
//                m_sofa_link.erase(it);
//                return;
//            }
//        }
//    }

//    void delDataout(const std::string & name) {
//        for (auto it=m_assist_dataout.cbegin();it!=m_assist_dataout.cend();it++) {
//            if ((*it)->getName() == name) {
//                m_assist_dataout.erase(it);
//                return;
//            }
//        }
//    }


//    void delLinkin(const std::string & name) {
//        for (auto it=m_assist_linkin.cbegin();it!=m_assist_linkin.cend();it++) {
//            if ((*it)->getName() == name){
//                m_assist_linkin.erase(it);
//                return;
//            }
//        }
//    }

    bool isFromSofa() { return m_from_sofa; }

    inline void save_object(core::helper::TreeElement::SPtr component) override {        
        if (isFromSofa()) {
            //Work around to save only connection from and to sofa components
            save_sofa_connection(component);
            return;
        }
        core::TaskNode::save_object(component);
    }

    void save_sofa_connection(core::helper::TreeElement::SPtr node) {        
        assist::core::helper::TreeElement::SPtr component = assist::core::helper::TreeElement::create(getClassName());

        //Do input links
        for (auto itd=getInputLinks().cbegin();itd!=getInputLinks().cend();itd++) {
            auto d = (*itd);
            d->save_connection(component);
        }

        //Do output links
        for (auto itd=getOutputLinks().cbegin();itd!=getOutputLinks().cend();itd++) {
            auto d = (*itd);
            d->save_connection(component);
        }

        //Do output links
        for (auto itd=getInOutputLinks().cbegin();itd!=getInOutputLinks().cend();itd++) {
            auto d = (*itd);
            d->save_connection(component);
        }

        for (unsigned i=0;i<component->childs().size();i++) {
            assist::core::helper::TreeElement::SPtr e = component->childs()[i];
            if (e->Value() == "Connection") {
                // Add connection without parent
                node->insertEndChild(e);
            }
        }


    }

private://must be defined befor dataout
//    std::set<SofaLink::SPtr> m_sofa_link;
    std::set<SofaDataOut::SPtr> m_assist_params;

//    std::set<SofaDataLinkIn::SPtr> m_assist_linkin;
    bool m_deleting,m_from_sofa;

    core::helper::TreeElement::SPtr m_shared_loaded;

    void releaseReference() {
        if (m_sofa_pointer) return;

        m_sofa_pointer = m_sofa_reference.get();
        m_sofa_reference = NULL;

        setAssistName(getSofaObject());
    }

    void takeReference() {
        if (m_sofa_pointer == NULL) return;

        m_sofa_reference = m_sofa_pointer;
        m_sofa_pointer = NULL;

        setAssistName(getSofaObject());
    }

    void setAssistName(sofa::core::objectmodel::BaseObject * sofa) {
//        if(m_sofa_pointer) d_name.setValue(std::string("* ") + m_sofa_pointer->getName());
//        else d_name.setValue(std::string("= ") + m_sofa_reference->getName());
        d_name.setValue(sofa->getName());

        if (m_shared_loaded) {
            m_shared_loaded->setAttribute("name",this->getName());
        }
    }
};

}
