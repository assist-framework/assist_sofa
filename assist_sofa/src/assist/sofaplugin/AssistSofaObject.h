#pragma once

#include <sofa/core/objectmodel/BaseData.h>
#include <assist/sofaplugin/SofaDataWrapper.h>
#include <assist/core/Context.h>
#include <boost/intrusive_ptr.hpp>

namespace assist::sofaplugin {

class BaseAssistSofaObject : public virtual sofa::core::objectmodel::Base, public core::BaseLinkContainer, public core::ParamsContainer, public core::InternalDataOwner  {
protected:

    std::map<sofa::core::objectmodel::BaseData*,sofaplugin::SofaParamsWrapper::SPtr> m_exported_data;

    std::set<std::shared_ptr<sofaplugin::SofaParamsWrapper> > m_wrap_sofa_data;
    core::InternalDataContainer m_internalData;

public:

    typedef boost::intrusive_ptr<BaseAssistSofaObject> SPtr;

    BaseAssistSofaObject()
    : m_internalData(this)
    {}

    virtual ~BaseAssistSofaObject() {}

    static inline SPtr toAssist(sofa::core::objectmodel::BaseObject::SPtr obj);

    virtual sofa::core::objectmodel::BaseObject * getSofa() = 0;

    virtual const std::string & getName() const = 0;

    virtual std::string getClassName() const = 0;

    virtual std::string getPathName() const = 0;

    virtual core::BaseConnectable * getConnectable(const std::string & data_name) = 0;

    const sofa::type::vector<sofa::core::objectmodel::BaseData*> & getDataFields() { return getSofa()->getDataFields(); }

    bool is_exported(sofa::core::objectmodel::BaseData* d) {
        return m_exported_data.find(d) != m_exported_data.cend();
    }

    SofaParamsWrapper::SPtr export_wrapper(sofa::core::objectmodel::BaseData* d) {
        auto it = m_exported_data.find(d);
        if (it == m_exported_data.cend()) {
            auto res = sofaplugin::SofaParamsWrapper::SPtr(new sofaplugin::SofaParamsWrapper(d));
            m_exported_data[d] = res;
            return res;
        }
        return it->second;
    }

    void delete_wrapper(sofa::core::objectmodel::BaseData* d) {
        m_exported_data.erase(d);
    }

    SofaParamsWrapper::WPtr getWrapper(sofa::core::objectmodel::BaseData* d) {
        auto it = m_exported_data.find(d);
        if (it == m_exported_data.cend()) return SofaParamsWrapper::WPtr();
        return it->second;
    }

    const std::map<sofa::core::objectmodel::BaseData*,sofaplugin::SofaParamsWrapper::SPtr> & getWrapperMap() {
        return m_exported_data;
    }


    const std::type_info& getTypeInfo() const override { return typeid(*this); }

     virtual core::InternalDataContainer & internalData() { return m_internalData; }

};

class SofaObject : public virtual BaseAssistSofaObject, public virtual sofa::core::objectmodel::BaseObject {
public:

    SOFA_CLASS(SofaObject,sofa::core::objectmodel::BaseObject);

    SofaObject(sofa::core::objectmodel::BaseObject * obj)
    : BaseAssistSofaObject()
    , m_sofa_object(obj) {
        obj->addSlave(this);
    }

    sofa::core::objectmodel::BaseObject * getSofa() override { return m_sofa_object; }

    const std::string getPath() const override {
        return m_sofa_object->getContext()->getRootContext()->getName() + "." + m_sofa_object->getPathName();
    }

    const std::string & getName() const { return m_sofa_object->getName(); }

    std::string getClassName() const { return m_sofa_object->getClassName(); }

    std::string getPathName() const override { return m_sofa_object->getPathName(); }

    core::BaseConnectable* getConnectable(const std::string & data_name) override {
        auto it = m_sofa_object->getDataAliases().find(data_name);
        if (it != m_sofa_object->getDataAliases().cend()) return export_wrapper(it->second).get();

        std::cerr << "Cannot find data " << data_name << " in " << m_sofa_object->getName() << std::endl;
        return NULL;
    }

    virtual void notify_connection(core::BaseConnectable * ,core::BaseConnectable * ) {}

    virtual void notify_disconnection(core::BaseConnectable * ,core::BaseConnectable * ) {}

private:
    sofa::core::objectmodel::BaseObject * m_sofa_object;//do not increment counter of SPtr in sofa ==> everithing will be delete as soon as the sofa object disapears
};


template<class SOFA_TYPE>
class AssistSofaObject : public BaseAssistSofaObject, public core::TaskContainer, public SOFA_TYPE {
public:

//    typedef typename SOFA_TYPE::SPtr SPtr;
    typedef AssistSofaObject<SOFA_TYPE> ASSIST_SOFA;

    SOFA_ABSTRACT_CLASS(SOFA_TEMPLATE(AssistSofaObject,SOFA_TYPE),SOFA_TYPE);

    sofa::core::objectmodel::BaseObject * getSofa() override { return this; }

    const std::string & getName() const override { return SOFA_TYPE::getName(); }

    const std::string getPath() const override {
        return this->getContext()->getRootContext()->getName() + "." + this->getPathName();
    }

    core::BaseConnectable* getConnectable(const std::string & data_name) override {
        auto it_sofa = getDataAliases().find(data_name);
        if (it_sofa != getDataAliases().cend()) return export_wrapper(it_sofa->second).get();

        auto it = getConnectableIterator();
        while (!it->end()) {
            core::BaseConnectable * pin = it->get();
            if (pin->getName() == data_name) return pin;
            it->next();
        }

        std::cerr << "Cannot find data " << data_name << " in " << getName() << std::endl;
        return NULL;

    }

    void notify_connection(core::BaseConnectable * src,core::BaseConnectable * dst) override {
        signal_connection.notify_event(src,dst);
    }

    void notify_disconnection(core::BaseConnectable * src,core::BaseConnectable * dst) override {
        signal_disconnection.notify_event(src,dst);
    }

    std::string getClassName() const override { return SOFA_TYPE::getClassName(); }

    std::string getPathName() const override { return SOFA_TYPE::getPathName(); }

    inline core::InitSignalOut initSignal(core::BaseSignalOut * /*l*/, const char * name, const char * help) {
        return core::InitSignalOut(name,help,this);
    }

    inline core::InitSignalIn initSignal(core::BaseSignalIn * /*l*/, const char * name, const char * help) {
        return core::InitSignalIn(name,help,this);
    }

    template<class T>
    inline core::BaseInitLink initLink(DataLinkIn<T> * /*l*/, const char * name, const char * help) {
        return core::BaseInitLink(name,help,this);
    }

    template<class T>
    inline core::BaseInitLink initLink(DataLinkOut<T> * /*l*/, const char * name, const char * help) {
        return core::BaseInitLink(name,help,this);
    }

    template<class T>
    inline core::TInitLinkVal<T> initLink(DataLinkInOut<T> * /*l*/, const T & v, const char * name, const char * help) {
        return core::TInitLinkVal<T>(name,v,help,this);
    }

    template<class T>
    inline core::TInitLinkRef<T> initLink(DataLinkInOut<T> * /*l*/, const char * name, const char * help) {
        return core::TInitLinkRef<T>(name,help,this);
    }


    template<class T>
    inline core::BaseInitLink initLink(DataListInput<T> * /*l*/, const char * name, const char * help) {
        return core::BaseInitLink(name,help,this);
    }

    template<class T>
    inline core::InitParamsValue<T> initParams(Params<T> * , const T & v, const char * name, const char * help) {
        return core::InitParamsValue<T>(v,name,help,this);
    }

    template<class T>
    inline core::InitParams<T> initParams(Params<T> * , const char * name, const char * help) {
        return core::InitParams<T>(name,help,this);
    }

    template<class T>
    inline core::InitDataOutValue<T> initDataOut(DataOut<T> * , const T & v, const char * name, const char * help) {
        return core::InitDataOutValue<T>(v,name,help,this);
    }

    template<class T>
    inline core::InitDataOut<T> initDataOut(DataOut<T> * , const char * name, const char * help) {
        return core::InitDataOut<T>(name,help,this);
    }
};


inline BaseAssistSofaObject::SPtr BaseAssistSofaObject::toAssist(sofa::core::objectmodel::BaseObject::SPtr obj) {
    auto res = sofa::core::objectmodel::SPtr_dynamic_cast<BaseAssistSofaObject>(obj);
    if (res) return res;

    for (auto it=obj->getSlaves().cbegin();it!=obj->getSlaves().cend();it++) {
        if (auto res = sofa::core::objectmodel::SPtr_dynamic_cast<BaseAssistSofaObject>(*it)) {
            return res;
        }
    }

    BaseAssistSofaObject::SPtr assist_id(new SofaObject(obj.get()));
    return assist_id;
}

}

