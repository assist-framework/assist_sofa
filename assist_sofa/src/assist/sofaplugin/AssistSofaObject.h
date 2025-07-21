#pragma once

#include <sofa/core/objectmodel/BaseData.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/core/Context.h>
#include <boost/intrusive_ptr.hpp>

namespace assist::sofaplugin {

class BaseAssistSofaObject : public virtual sofa::core::objectmodel::Base, public core::BaseLinkContainer, public core::ParamsContainer, public core::InternalDataOwner  {
protected:
    core::InternalDataContainer m_internalData;

public:

    typedef boost::intrusive_ptr<BaseAssistSofaObject> SPtr;

    BaseAssistSofaObject()
    : m_internalData(this)
    {}

    virtual ~BaseAssistSofaObject() {}

    virtual sofa::core::objectmodel::BaseObject * getSofa() = 0;

    virtual const char * getName() const override = 0;

    virtual std::string getClassName() const override = 0;

    virtual std::string getPathName() const override = 0;

    virtual core::BaseConnectable * getConnectable(const std::string & data_name) = 0;

    const sofa::type::vector<sofa::core::objectmodel::BaseData*> & getDataFields() { return getSofa()->getDataFields(); }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    virtual core::InternalDataContainer & internalData() override { return m_internalData; }

    sofa::core::objectmodel::BaseData * findSofaData(const std::string & name) {
        auto it = getSofa()->getDataAliases().find(name);
        if (it!=getSofa()->getDataAliases().cend()) return it->second;

        auto & data = getSofa()->getDataFields();
        for (auto it = data.cbegin();it!=data.cend();it++) {
            if ((*it)->getName() == name) return *it;
        }
        return NULL;
    }

    sofa::core::objectmodel::BaseLink * findSofaLink(const std::string & name) {
        auto it = getSofa()->getLinkAliases().find(name);
        if (it!=getSofa()->getLinkAliases().cend()) return it->second;

        auto & data = getSofa()->getLinks();
        for (auto it = data.cbegin();it!=data.cend();it++) {
            if ((*it)->getName() == name) return *it;
        }
        return NULL;
    }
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

    const char * getName() const override { return m_sofa_object->getName().c_str(); }

    std::string getClassName() const override { return m_sofa_object->getClassName(); }

    std::string getPathName() const override { return m_sofa_object->getPathName(); }

    core::BaseConnectable* getConnectable(const std::string & data_name) override {
        auto it = m_sofa_object->getDataAliases().find(data_name);
        if (it != m_sofa_object->getDataAliases().cend()) {
            return toAssist(it->second).get();
        }

        std::cerr << "Cannot find data " << data_name << " in " << m_sofa_object->getName() << std::endl;
        return NULL;
    }

    virtual void notify_connection(core::BaseConnectable * ,core::BaseConnectable * ) override {}

    virtual void notify_disconnection(core::BaseConnectable * ,core::BaseConnectable * ) override {}

private:
    sofa::core::objectmodel::BaseObject * m_sofa_object;//do not increment counter of SPtr in sofa ==> everithing will be delete as soon as the sofa object disapears
};


template<class SOFA_TYPE>
class AssistSofaObject : public BaseAssistSofaObject, public core::TaskContainer, public SOFA_TYPE {
public:

//    typedef typename SOFA_TYPE::SPtr SPtr;
    typedef AssistSofaObject<SOFA_TYPE> ASSIST_SOFA;

    AssistSofaObject() {

    }


    SOFA_ABSTRACT_CLASS(SOFA_TEMPLATE(AssistSofaObject,SOFA_TYPE),SOFA_TYPE);

    sofa::core::objectmodel::BaseObject * getSofa() override { return this; }

    const char * getName() const override { return SOFA_TYPE::getName().c_str(); }

    const std::string getPath() const override {
        return this->getContext()->getRootContext()->getName() + "." + this->getPathName();
    }

    core::BaseConnectable* getConnectable(const std::string & data_name) override {
        auto it_sofa = getDataAliases().find(data_name);
        if (it_sofa != getDataAliases().cend()) {
            return toAssist(it_sofa->second).get();
        }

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

static inline BaseAssistSofaObject::SPtr toAssist(sofa::core::objectmodel::BaseObject::SPtr obj) {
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

static inline BaseAssistSofaObject::SPtr toAssist(sofa::core::objectmodel::BaseObject * obj) {
    auto res = dynamic_cast<BaseAssistSofaObject *>(obj);
    if (res) return res;

    for (auto it=obj->getSlaves().cbegin();it!=obj->getSlaves().cend();it++) {
        if (auto res = sofa::core::objectmodel::SPtr_dynamic_cast<BaseAssistSofaObject>(*it)) {
            return res;
        }
    }

    BaseAssistSofaObject::SPtr assist_id(new SofaObject(obj));
    return assist_id;
}

}

