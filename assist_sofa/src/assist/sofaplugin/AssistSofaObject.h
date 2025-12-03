#pragma once

#include <sofa/core/objectmodel/BaseData.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/core/Context.h>
#include <boost/intrusive_ptr.hpp>

namespace assist::sofaplugin {

class BaseAssistSofaWrapper : public virtual core::BaseNode, public virtual sofa::core::objectmodel::Base {
protected:
    core::InternalDataContainer m_internalData;

public:

    typedef boost::intrusive_ptr<BaseAssistSofaWrapper> SPtr;

    BaseAssistSofaWrapper()
    : m_internalData(this)
    {}

    virtual ~BaseAssistSofaWrapper() {}

    virtual sofa::core::objectmodel::BaseObject * getSofa() = 0;

    const char * getName() const override { return BaseNode::getName();}

    virtual std::string getClassName() const override = 0;

    virtual std::string getPathName() const override = 0;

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

class SofaObject : public virtual BaseAssistSofaWrapper, public virtual sofa::core::objectmodel::BaseObject {
public:

    SOFA_CLASS(SofaObject,sofa::core::objectmodel::BaseObject);

    SofaObject(sofa::core::objectmodel::BaseObject * obj)
    : BaseAssistSofaWrapper()
    , m_sofa_object(obj) {}

    sofa::core::objectmodel::BaseObject * getSofa() override { return m_sofa_object; }

    const char * getName() const override { return m_sofa_object->getName().c_str(); }

    std::string getClassName() const override { return m_sofa_object->getClassName(); }

    std::string getPathName() const override { return m_sofa_object->getPathName(); }

private:
    sofa::core::objectmodel::BaseObject * m_sofa_object;//do not increment counter of SPtr in sofa ==> everithing will be delete as soon as the sofa object disapears
};

class BaseAssistInSofaObject : public virtual BaseAssistSofaWrapper,
                               public virtual core::BaseLocalTask,
                               public virtual core::BaseLinkContainer,
                               public virtual core::TaskContainer,
                               public virtual core::SignalContainer {
public:

    virtual const char * getName() const = 0;

    core::BaseLocalTask * getTask() { return this; }

    unsigned execID() override { return 0; }

    const char * getHelp() const override { return BaseNode::getDescription(); }

};


template<class SOFA_TYPE>
class AssistSofaObject : public virtual BaseAssistInSofaObject, public virtual SOFA_TYPE {
public:

    typedef AssistSofaObject<SOFA_TYPE> ASSIST_SOFA;

    SOFA_ABSTRACT_CLASS(SOFA_TEMPLATE(AssistSofaObject,SOFA_TYPE),SOFA_TYPE);

    AssistSofaObject()
    {
        register_task(this);
    }

    sofa::core::objectmodel::BaseObject * getSofa() override { return this; }

    const char * getName() const override { return SOFA_TYPE::getName().c_str(); }

    std::string getPath() const override {
        return this->getContext()->getRootContext()->getName() + "." + this->getPathName();
//        return getPathName();
    }

//    const std::string getPath() const override {
//        return this->getContext()->getRootContext()->getName() + "." + this->getPathName();
//    }

//    core::BaseConnectable* getConnectable(const std::string & data_name) {
//        auto it_sofa = getDataAliases().find(data_name);
//        if (it_sofa != getDataAliases().cend()) {
//            return toAssist(it_sofa->second);
//        }
//#ifdef NOINPUT
//        auto it = getConnectableIterator();
//        while (!it->end()) {
//            core::BaseConnectable * pin = it->get();
//            if (pin->getName() == data_name) return pin;
//            it->next();
//        }
//#endif
//        // if (auto res = getInputLink(data_name)) return res;
//        // if (auto res = getOutputLink(data_name)) return res;
//        // if (auto res = getInOutputLink(data_name)) return res;
//        // if (auto res = getOutputSignal(data_name)) return res;
//        // if (auto res = getDataListInput(data_name)) return res;
//        // if (auto res = getDataOut(data_name)) return res;

//        std::cerr << "Cannot find data " << data_name << " in " << getName() << std::endl;
//        return NULL;
//    }

    std::string getClassName() const override { return SOFA_TYPE::getClassName(); }

    std::string getPathName() const override { return SOFA_TYPE::getPathName(); }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

};

static inline BaseAssistSofaWrapper * toAssist(sofa::core::objectmodel::BaseObject::SPtr obj) {
    auto res = sofa::core::objectmodel::SPtr_dynamic_cast<BaseAssistSofaWrapper>(obj);
    if (res) return res.get();

    for (auto it=obj->getSlaves().cbegin();it!=obj->getSlaves().cend();it++) {
        if (auto res = sofa::core::objectmodel::SPtr_dynamic_cast<BaseAssistSofaWrapper>(*it)) {
            return res.get();
        }
    }

    SofaObject * new_obj = new SofaObject(obj.get());
    obj->addSlave(new_obj);
    return new_obj;
}

static inline BaseAssistSofaWrapper * toAssist(sofa::core::objectmodel::BaseObject * obj) {
    if (obj == NULL) return NULL;

    auto res = dynamic_cast<BaseAssistSofaWrapper *>(obj);
    if (res) return res;

    auto & slaves = obj->getSlaves();
    for (auto it=slaves.cbegin();it!=slaves.cend();it++) {
        if (auto res = sofa::core::objectmodel::SPtr_dynamic_cast<BaseAssistSofaWrapper>(*it)) {
            return res.get();
        }
    }

    SofaObject * new_obj = new SofaObject(obj);
    obj->addSlave(new_obj);
    return new_obj;
}

}

