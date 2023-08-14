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
        return m_data->getValueString();
    }

    void setValueString(const char * str) override {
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

class SofaDataOut : public core::BaseDataLinkContainer, public virtual core::BaseDataContainer {
public:

    typedef std::shared_ptr<SofaDataOut> SPtr;

    sofa::core::objectmodel::DataCallback m_call_back;

    SofaDataOut(const core::BaseLink::InitLink & init,sofa::core::objectmodel::BaseData * d)
    : BaseLink(init)
    , core::BaseDataLinkContainer()
    , m_data(d)
    , m_internalData(this)
    , m_nmodifs(0) {
        m_call_back.addInput(m_data);
        m_call_back.addCallback([this]() {
            endEdit();
        });

        init.m_owner->registerOutputData(this);
    }

    virtual ~SofaDataOut() {
        if (m_owner)
            m_owner->unregisterOutputData(this);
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

private:
    sofa::core::objectmodel::BaseData * m_data;
    core::InternalDataContainer m_internalData;
    unsigned m_nmodifs;
};


class SofaDataLinkIn : public core::BaseDataLinkIn {
public:

    typedef std::shared_ptr<SofaDataLinkIn> SPtr;

    SofaDataLinkIn(const core::BaseLink::InitLink & init,sofa::core::objectmodel::BaseData * d)
    : BaseDataLinkIn(init)
    , m_data(d)
    , m_internalData(this) {
        init.m_owner->registerInputLink(this);
    }

    virtual ~SofaDataLinkIn() {
        if (m_owner)
            m_owner->unregisterInputLink(this);
    }

    core::BaseDataContainer * getLinked() const {
        return NULL;
    }

    void disconnect(core::BaseDataContainer * ) {

    }

    bool isConnected() const {
        return false;
    }

    bool hasData(core::BaseDataContainer * d) override { return d==getLinked(); }

    void add_task_on_event(const std::type_info & /*info*/, core::TaskNode * /*i*/,core::LocalTask* /*t*/) override {
//        if (m_link) m_link->add_task_on_event(info,i,t);
    }

    void del_task_on_event(const std::type_info & /*info*/, core::TaskNode * /*i*/,core::LocalTask* /*t*/) override {
//        if (m_link) m_link->del_task_on_event(info,i,t);
    }


    bool canConnect(const std::type_info & /*l*/) {
        return false;
    }

    void connect(core::BaseDataContainer * /*l*/) {}

    const std::type_info& getTypeInfo() const {
        return *m_data->getValueTypeInfo()->type_info();
    }

    core::InternalDataContainer & internalData() override { return m_internalData; }

private:
    sofa::core::objectmodel::BaseData * m_data;
    core::InternalDataContainer m_internalData;
};

}
