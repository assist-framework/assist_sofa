#pragma once

#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/objectmodel/BaseContext.h>
#include <sofa/core/objectmodel/Context.h>

#include <assist/core/model/Base.h>
#include <assist/core/model/links/DataOut.h>


namespace assist::sofaplugin {

class SofaParam : public core::BaseParameter, public virtual core::BaseDataContainer {
public:

    typedef std::shared_ptr<SofaParam> SPtr;

    sofa::core::objectmodel::DataCallback m_call_back;

    SofaParam(const BaseInitParams & init,sofa::core::objectmodel::BaseData * d)
    : BaseParameter(init)
    , m_data(d)
    , m_internalData(this)
    , m_nmodifs(0) {
        m_call_back.addInput(m_data);
        m_call_back.addCallback([this]() {
            endEdit();
        });
    }

    bool hasData(BaseDataContainer * d) override { return d==this; }

    void add_task_on_event(const std::type_info & info, core::TaskNode * i,core::LocalTask* t) override {
        core::BaseDataContainer::add_task_on_event(info,i,t);
    }

    void del_task_on_event(const std::type_info & info, core::TaskNode * i,core::LocalTask* t) override {
        core::BaseDataContainer::del_task_on_event(info,i,t);
    }

    const std::string & getName() const override {
        return m_data->getName();
    }

    std::string getValueString() const override {
        if (m_data->parentData.isSet())
            return m_data->parentData.getPath();
        else
            return m_data->getValueString();
    }

    void setValueString(const char * str) override {
        std::string value(str);
        if (value.empty()) return;

        if (str[0]=='@') {
            std::cout << "DO LINK" << std::endl;
            return;
        }

        m_data->read(str);
    }

    const void * getValueVoid() override {
        return (const void*) m_data->getValueVoidPtr();
    }

    void * beginEditVoid() override {
        return (void*) m_data->getValueVoidPtr();
    }

    long getNumberOfModification() const override {
        return m_nmodifs;
    }

    core::InternalDataContainer & internalData() override { return m_internalData; }

    const std::type_info& getTypeInfo() const {
        return *m_data->getValueTypeInfo()->type_info();
    }

    void endEdit() override {
//        m_data->endEditVoidPtr();
        m_nmodifs++;
        notify_event(core::TaskEvent_Modification::create(this));
    }

private:
    sofa::core::objectmodel::BaseData * m_data;
    core::InternalDataContainer m_internalData;
    unsigned m_nmodifs;
};


class SofaLink : public core::BaseParameter, public virtual core::BaseDataContainer {
public:

    typedef std::shared_ptr<SofaLink> SPtr;

    SofaLink(const BaseInitParams & init,sofa::core::objectmodel::BaseLink * d)
    : BaseParameter(init)
    , m_link(d)
    , m_internalData(this)
    , m_nmodifs(0) {}

    bool hasData(BaseDataContainer * d) override { return d==this; }

    void add_task_on_event(const std::type_info & info, core::TaskNode * i,core::LocalTask* t) override {
        core::BaseDataContainer::add_task_on_event(info,i,t);
    }

    void del_task_on_event(const std::type_info & info, core::TaskNode * i,core::LocalTask* t) override {
        core::BaseDataContainer::del_task_on_event(info,i,t);
    }

    const std::string & getName() const override {
        return m_link->getName();
    }

    std::string getValueString() const override {
        return m_link->getLinkedPath();
    }

    void setValueString(const char * str) override {
        m_link->read(str);
    }

    const void * getValueVoid() override {
        return (const void*) m_link;
    }

    void * beginEditVoid() override {
        return (void*) m_link;
    }

    long getNumberOfModification() const override {
        return m_nmodifs;
    }

    core::InternalDataContainer & internalData() override { return m_internalData; }

    const std::type_info& getTypeInfo() const {
        return typeid(*m_link);
    }

    void endEdit() override {
//        m_data->endEditVoidPtr();
        m_nmodifs++;
        notify_event(core::TaskEvent_Modification::create(this));
    }

private:
    sofa::core::objectmodel::BaseLink * m_link;
    core::InternalDataContainer m_internalData;
    unsigned m_nmodifs;
};

class SofaDataOut : public core::BaseDataLinkContainer, public virtual core::BaseDataContainer, public sofa::core::objectmodel::DDGNode {
public:

    typedef std::shared_ptr<SofaDataOut> SPtr;

//    sofa::core::objectmodel::DataCallback m_call_back;

    SofaDataOut(const core::BaseLink::InitLink & init,sofa::core::objectmodel::BaseData * d)
    : BaseLink(init)
    , core::BaseDataLinkContainer()
    , m_data(d)
    , m_internalData(this)
    , m_nmodifs(0) {
//        m_call_back.addInput(m_data);
//        m_call_back.addCallback([this]() {
//            endEdit();
//        });

        init.m_owner->registerOutputData(this);
        m_data->addInput(this);
    }

    virtual ~SofaDataOut() {
        if (m_owner)
            m_owner->unregisterOutputData(this);

        for (auto it=m_data->getInputs().cend();it!=m_data->getInputs().cend();it++) {
            if ((*it)==this) m_data->delInput(this);
        }
    }

    bool hasData(BaseDataContainer * d) override { return d==this; }

    void add_task_on_event(const std::type_info & info, core::TaskNode * i,core::LocalTask* t) override {
        core::BaseDataContainer::add_task_on_event(info,i,t);
    }

    void del_task_on_event(const std::type_info & info, core::TaskNode * i,core::LocalTask* t) override {
        core::BaseDataContainer::del_task_on_event(info,i,t);
    }

    const std::string & getName() const override {
        return m_data->getName();
    }

    std::string getValueString() const override {
        return m_data->getValueString();
    }

    void setValueString(const char * str) override {
        m_data->read(str);
    }

    const void * getValueVoid() override {
        return (void*) m_data->getValueVoidPtr();
    }

    void * beginEditVoid() override {
        return (void*) m_data->getValueVoidPtr();
    }

    long getNumberOfModification() const override {
        return 0;
    }

    core::InternalDataContainer & internalData() override { return m_internalData; }

    const std::type_info& getTypeInfo() const {
        return *m_data->getValueTypeInfo()->type_info();
    }

    void endEdit() override {
//        m_data->endEditVoidPtr();
        m_nmodifs++;
        notify_event(core::TaskEvent_Modification::create(this));
    }

    void update() override {
        std::cout << "UPDATE IS CALLED in SofaDataLinkIn" << std::endl;
    }

    sofa::core::objectmodel::BaseData * getData() { return m_data; }

private:
    sofa::core::objectmodel::BaseData * m_data;
    core::InternalDataContainer m_internalData;
    unsigned m_nmodifs;
};


class SofaDataLinkIn : public core::BaseDataLinkIn, public sofa::core::objectmodel::DDGNode {
public:

    typedef std::shared_ptr<SofaDataLinkIn> SPtr;

    SofaDataLinkIn(const core::BaseLink::InitLink & init,sofa::core::objectmodel::BaseData * d)
    : BaseDataLinkIn(init)
    , m_data(d)
    , m_internalData(this)
    , m_caster(core::helper::CanCast::create(*m_data->getValueTypeInfo()->type_info()))
    , m_sofa_link(NULL)
//    , m_assist_link(NULL)
    {
        init.m_owner->registerInputLink(this);
        m_data->addInput(this);
    }

    virtual ~SofaDataLinkIn() {
        if (m_owner)
            m_owner->unregisterInputLink(this);

        for (auto it=m_data->getInputs().cend();it!=m_data->getInputs().cend();it++) {
            if ((*it)==this) m_data->delInput(this);
        }
    }

    core::BaseDataContainer * getLinked() const {
        if (! m_data->parentData.isSet())
//            return m_assist_link;
            return NULL;

        sofa::core::objectmodel::BaseData * target = m_data->parentData.getTarget();

        for (auto it=target->getInputs().cbegin();it!=target->getInputs().cend();it++) {
            if (m_sofa_link == (*it)) {
                return m_sofa_link;
            }
        }
        return NULL;
    }

    void disconnect(core::BaseDataContainer * ) {
        m_data->parentData.unSet();
//        m_assist_link = NULL;
    }

    void update() override {
        std::cout << "UPDATE IS CALLED in SofaDataLinkIn" << std::endl;
    }

    bool isConnected() const {
        return getLinked()!=NULL;//m_data->parentData.isSet();
    }

    bool hasData(core::BaseDataContainer * d) override { return d==getLinked(); }

    void add_task_on_event(const std::type_info & info, core::TaskNode * i,core::LocalTask* t) override {
        if (getLinked()) getLinked()->add_task_on_event(info,i,t);
    }

    void del_task_on_event(const std::type_info & info, core::TaskNode * i,core::LocalTask* t) override {
        if (getLinked()) getLinked()->del_task_on_event(info,i,t);
    }

    bool canConnect(const std::type_info & l) {
        return m_caster->canCast(l);
    }

    void connect(core::BaseDataContainer * l) {
        if (l==NULL) return;
        if (! canConnect(l->getTypeInfo())) return;

        if (SofaDataOut * sofa = dynamic_cast<SofaDataOut*>(l)) {
            m_data->setParent(sofa->getData());
            m_sofa_link = sofa;
//            m_assist_link = NULL;
        }
//        else if (! m_data->parentData.isSet()){
//            m_assist_link = l;
//            m_sofa_link = NULL;
//        }
    }

    const std::type_info& getTypeInfo() const {
        return *m_data->getValueTypeInfo()->type_info();
    }

    core::InternalDataContainer & internalData() override { return m_internalData; }

private:
    sofa::core::objectmodel::BaseData * m_data;
    core::InternalDataContainer m_internalData;
    core::helper::CanCast::UPtr m_caster;
    SofaDataOut * m_sofa_link;
//    core::BaseDataContainer * m_assist_link;
};

}
