#pragma once

#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/objectmodel/BaseContext.h>
#include <sofa/core/objectmodel/Context.h>

#include <assist/core/Context.h>
#include <assist/sofaplugin/SofaSimulation.h>
#include <assist/sofaplugin/SofaDataWrapper.h>

namespace assist::sofaplugin {

class SofaObject : public core::TaskNode, public sofa::core::objectmodel::DDGNode {
public:
    typedef std::shared_ptr<SofaObject> SPtr;
    typedef std::weak_ptr<SofaObject> WPtr;

    class PinSofaObject : public assist::core::BaseDataLinkIn, public core::DataTaskInstaller {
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
            if (m_owner)
                m_owner->unregisterInputLink(this);

            disconnect(NULL);
        }

        void add_task_on_event(const std::type_info * info, Base * i,core::LocalTask* t) override {
            if (getLinked()) getLinked()->add_task_on_event(info,i,t);
        }

        void del_task_on_event(const std::type_info * info, Base * i,core::LocalTask* t) override {
            if (getLinked()) getLinked()->del_task_on_event(info,i,t);
        }

        size_t getSofaId() const {
            if (m_link == NULL) {
                return (size_t) this;
            }

            std::string path = m_object->getSofaObject()->getPathName();
            std::size_t id = std::hash<std::string>{}(path);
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


        bool canConnect(const std::type_info & l) {
            return m_caster->canCast(l);
        }

        void connect(core::BaseDataContainer * l) {
            if (l==NULL) return;
            if (m_link) {
                if (m_link->getDataContainer() == l) return;
                disconnect(m_link->getDataContainer());
            }

            BaseDataSofaContext * sofa_pin = NULL;
            m_caster->doCast(typeid(BaseDataSofaContext),(void**)&sofa_pin,(void*)l->getValueVoid());

            if (sofa_pin) {
                sofa::simulation::Node * sofa_ctx = dynamic_cast<sofa::simulation::Node *>(m_object->getSofaObject()->getContext());
                sofa::simulation::Node * pin_ctx = dynamic_cast<sofa::simulation::Node *>(sofa_pin->getRoot());
                if (sofa_ctx != pin_ctx) {
//                    if (sofa_ctx) sofa_ctx->removeObject(m_object->getSofaObject());
                    pin_ctx->addObject(m_object->getSofaObject());
                }

                m_object->releaseReference();
                m_link=sofa_pin;
                m_link->getDataContainer()->addListner(this);
                m_object->setId(getSofaId());

                m_object->m_shared_loaded = sofa_pin->getLoadedData(m_object->getSofaObject());

                if (m_owner) m_owner->notify_connection(this);
            }
        }

        void disconnect(core::BaseDataContainer * ) {
            if (m_link) {
                auto root = m_link->getRoot();
                m_link->getDataContainer()->delListner(this);
                m_link = NULL;

                m_object->takeReference();
                if (root == m_object->getSofaObject()->getContext())
                    root->removeObject(m_object->getSofaObject());
                m_object->setId(getSofaId());

                m_object->m_shared_loaded = NULL;

                if (m_owner) m_owner->notify_disconnection(this);
            }
        }

        bool isConnected() const override { return getLinked()!=NULL; }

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

public:
    PinSofaObject d_sofa_object;

    SofaObject(sofa::core::objectmodel::BaseObject * obj, bool reference)
    : d_sofa_object(initLink(&d_sofa_object,"root","root of sofa"), this)
    , m_deleting(false)
    , m_from_sofa(! reference)
    , m_shared_loaded(NULL) {
        if (reference) {
            m_sofa_reference = obj;
            m_sofa_pointer = NULL;
        } else {
            m_sofa_reference = NULL;
            m_sofa_pointer = obj;
        }

        sofa::core::objectmodel::DDGNode::addInput(&obj->name);
        setId(d_sofa_object.getSofaId());
        setAssistName();

        installTask("context_connection", std::bind(&SofaObject::context_connection,this,std::placeholders::_1))
//        .addRequirements(core::TaskRequirement_Connected::create({&d_sofa_object}))
//        .addInputs(core::TaskInput_OnModification::create({&d_sofa_object}))
//        .addInputs(core::TaskInput_OnTaskValidation::create())
        .addInputs(core::TaskInput_OnModification::create({&d_sofa_object}))
//        .addInputs(core::TaskInput_OnTaskValidation::create())
        .addInputs(core::TaskInput_OnDisconnection::create({&d_sofa_object}))
        .addInputs(core::TaskInput_OnConnection::create({&d_sofa_object}))
        ;

//        for (auto it=getSofaObject()->getDataFields().cbegin();it!=getSofaObject()->getDataFields().cend();it++) {
//            auto data = *it;
//            core::BaseParameter::BaseInitParams initParam(data->getName(), data->getHelp(), this);
//            SofaParam::SPtr param(new SofaParam(initParam,data));
//            m_sofa_params.insert(param);
//        }
    }

    void context_connection(core::TaskEvent * ) {
        if (d_sofa_object.getAssistContext() == NULL) {
            m_shared_loaded = NULL;
        } else {
            m_shared_loaded = d_sofa_object.getAssistContext()->getLoadedData(getSofaObject());
            if (m_shared_loaded) {
                m_shared_loaded->setAttribute("name",this->getName());
            }
        }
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

    virtual ~SofaObject() {
        m_deleting = true; // start delete from assist
    }

    /// Notify links that the DGNode has been modified
    void notifyEndEdit() override {
        setAssistName();
        setId(d_sofa_object.getSofaId());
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
            core::Context::getRootContext()->delObject(this);
        }
    }

    sofa::core::objectmodel::BaseObject * getSofaObject() const {
        if (m_sofa_pointer) return m_sofa_pointer;
        return m_sofa_reference.get();
    }

    SofaParam::SPtr addParams(const std::string & name) {
        for (auto it=m_sofa_params.cbegin();it!=m_sofa_params.cend();it++) {
            if ((*it)->getName()==name) return *it;
        }

        sofa::core::objectmodel::BaseData * data = getSofaData(name);
        if (data == NULL) {
            serr << "Cannot create data with name " << name << sendl;
            return NULL;
        }
        core::BaseParameter::BaseInitParams initParam(data->getName(), data->getHelp(), this);
        SofaParam::SPtr param(new SofaParam(initParam,data));
        m_sofa_params.insert(param);
        return param;
    }

    SofaLink::SPtr addLink(const std::string & name) {
        for (auto it=m_sofa_link.cbegin();it!=m_sofa_link.cend();it++) {
            if ((*it)->getName()==name) return *it;
        }

        sofa::core::objectmodel::BaseLink * link = getSofaLink(name);
        if (link == NULL) {
            serr << "Cannot create link with name " << name << sendl;
            return NULL;
        }
        core::BaseParameter::BaseInitParams initParam(link->getName(), link->getHelp(), this);
        SofaLink::SPtr param(new SofaLink(initParam,link));
        m_sofa_link.insert(param);

        return param;
    }

    SofaDataOut::SPtr addDataout(const std::string & name) {
        for (auto it=m_assist_dataout.cbegin();it!=m_assist_dataout.cend();it++) {
            if ((*it)->getName()==name) return *it;
        }
        sofa::core::objectmodel::BaseData * data = getSofaData(name);
        if (data == NULL) {
            serr << "Cannot create data with name " << name << sendl;
            return NULL;
        }
        core::BaseDataOut::InitLink initLink(data->getName(), data->getHelp(), this);
        SofaDataOut::SPtr dataout(new SofaDataOut(initLink,data));
        m_assist_dataout.insert(dataout);
        return dataout;
    }

    SofaDataLinkIn::SPtr addLinkin(const std::string & name) {
        for (auto it=m_assist_linkin.cbegin();it!=m_assist_linkin.cend();it++) {
            if ((*it)->getName()==name) return *it;
        }
        sofa::core::objectmodel::BaseData * data = getSofaData(name);
        if (data == NULL) {
            serr << "Cannot create data with name " << name << sendl;
            return NULL;
        }
        core::BaseDataOut::InitLink initLink(data->getName(), data->getHelp(), this);
        SofaDataLinkIn::SPtr datain(new SofaDataLinkIn(this,initLink,data));
        m_assist_linkin.insert(datain);
        return datain;
    }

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
        if (setSofaLink(name,value)) return;

//        serr << "Error data = '" << name << "' does not exist nor in sofa nor in assist" << sendl;
    }

    bool setSofaParam(const std::string & name, const std::string & value) {
        //If it's not a known parameter seach in sofa
        auto * data = getSofaData(name);
        if (data == NULL) return false;

        data->read(value);
        return true;

        SofaParam::SPtr param = addParams(name);
        if (param) {
            param->setValueString(value.c_str());
//            data->read(value);
            return true;
        }
        return false;
    }

    bool setSofaLink(const std::string & name, const std::string & value) {
        //If it's not a known parameter seach in sofa
        auto * data = getSofaData(name);
        if (data == NULL) return false;

        SofaLink::SPtr link = addLink(name);
        if (link) {
            link->setValueString(value.c_str());
            return true;
        }
        return false;
    }

    bool containsParams(const std::string & str) const {
        for (auto it=m_sofa_params.cbegin();it!=m_sofa_params.cend();it++) {
            if ((*it)->getName() == str) return true;
        }
        return false;
    }

    bool containsLink(const std::string & str) const {
        for (auto it=m_sofa_link.cbegin();it!=m_sofa_link.cend();it++) {
            if ((*it)->getName() == str) return true;
        }
        return false;
    }

    bool containsDataout(const std::string & str) const {
        for (auto it=m_assist_dataout.cbegin();it!=m_assist_dataout.cend();it++) {
            if ((*it)->getName() == str) return true;
        }
        return false;
    }

    bool containsLinkin(const std::string & str) const {
        for (auto it=m_assist_linkin.cbegin();it!=m_assist_linkin.cend();it++) {
            if ((*it)->getName() == str) return true;
        }
        return false;
    }

    void delParams(const std::string & name) {
        for (auto it=m_sofa_params.cbegin();it!=m_sofa_params.cend();it++) {
            if ((*it)->getName() == name) {
                m_sofa_params.erase(it);
                return;
            }
        }
    }

    void delLink(const std::string & name) {
        for (auto it=m_sofa_link.cbegin();it!=m_sofa_link.cend();it++) {
            if ((*it)->getName() == name) {
                m_sofa_link.erase(it);
                return;
            }
        }
    }

    void delDataout(const std::string & name) {
        for (auto it=m_assist_dataout.cbegin();it!=m_assist_dataout.cend();it++) {
            if ((*it)->getName() == name) {
                m_assist_dataout.erase(it);
                return;
            }
        }
    }


    void delLinkin(const std::string & name) {
        for (auto it=m_assist_linkin.cbegin();it!=m_assist_linkin.cend();it++) {
            if ((*it)->getName() == name){
                m_assist_linkin.erase(it);
                return;
            }
        }
    }

    core::BaseDataLinkIn::WPtr getInputLink(const std::string & name) override {
        auto link = TaskNode::getObjectFromName(name,m_links_input);
        if (link.lock()) return link;

        auto new_link = addLinkin(name);
        return new_link;
    }

    core::BaseDataOut::WPtr getOutputData(const std::string & name) override {
        auto dataout = TaskNode::getObjectFromName(name,m_data_output);
        if (dataout.lock()) return dataout;

        auto new_dataout = addDataout(name);
        return new_dataout;
    }

    bool isFromSofa() { return m_from_sofa; }

    inline void load_object(core::helper::TreeElement::SPtr e) override {
        core::TaskNode::load_object(e);
    }

    inline void save_object(core::helper::TreeElement::SPtr component) override {
        if (isFromSofa()) return;
        core::TaskNode::save_object(component);
    }

//    static SofaObject::SPtr createSofaObject(core::helper::TreeElement::SPtr node);

private://must be defined befor dataout
    sofa::core::objectmodel::BaseObject::SPtr m_sofa_reference;
    sofa::core::objectmodel::BaseObject* m_sofa_pointer;

    std::set<SofaParam::SPtr> m_sofa_params;
    std::set<SofaLink::SPtr> m_sofa_link;
    std::set<SofaDataOut::SPtr> m_assist_dataout;
    std::set<SofaDataLinkIn::SPtr> m_assist_linkin;
    bool m_deleting,m_from_sofa;

    core::helper::TreeElement::SPtr m_shared_loaded;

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

        if (m_shared_loaded) {
            m_shared_loaded->setAttribute("name",this->getName());
        }
    }
};

}
