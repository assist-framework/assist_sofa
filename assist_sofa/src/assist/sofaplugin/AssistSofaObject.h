#pragma once

#include <sofa/core/objectmodel/BaseData.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/core/Context.h>
#include <boost/intrusive_ptr.hpp>

namespace assist::sofaplugin {

class BaseAssistSofaObject : public virtual core::Initializer, public virtual core::BaseLocalTask, public virtual core::TaskNode,
    public virtual sofa::core::objectmodel::Base, public virtual core::BaseLinkContainer, public virtual core::ParamsContainer, public virtual core::InternalDataOwner  {
protected:
    core::InternalDataContainer m_internalData;

public:

    typedef boost::intrusive_ptr<BaseAssistSofaObject> SPtr;

    BaseAssistSofaObject()
    : core::BaseLocalTask()
    , m_internalData(this)
    {
        register_task(this);
    }

    virtual ~BaseAssistSofaObject() {}

    virtual sofa::core::objectmodel::BaseObject * getSofa() = 0;

    const char * getName() const override { return BaseNode::getName();}

    const char * getHelp() const override { return BaseNode::getDescription(); }

    core::BaseLocalTask * getTask() { return this; }

    unsigned execID() override { return 0; }

    virtual std::string getClassName() const override = 0;

    virtual std::string getPathName() const override = 0;

//    virtual core::BaseConnectable * getConnectable(const std::string & data_name) = 0;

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
    , m_sofa_object(obj) {}

    sofa::core::objectmodel::BaseObject * getSofa() override { return m_sofa_object; }

    const std::string getPath() const override {
        return m_sofa_object->getContext()->getRootContext()->getName() + "." + m_sofa_object->getPathName();
    }

    const char * getName() const override { return m_sofa_object->getName().c_str(); }

    std::string getClassName() const override { return m_sofa_object->getClassName(); }

    std::string getPathName() const override { return m_sofa_object->getPathName(); }

    std::string getPath() override { return m_sofa_object->getPathName(); }

    core::BaseTaskPolicy* getPolicy() override { return nullptr; }
//    core::BaseConnectable* getConnectable(const std::string & data_name) override {
//        auto it = m_sofa_object->getDataAliases().find(data_name);
//        if (it != m_sofa_object->getDataAliases().cend()) {
//            return toAssist(it->second);
//        }

//        std::cerr << "Cannot find data " << data_name << " in " << m_sofa_object->getName() << std::endl;
//        return NULL;
//    }

private:
    sofa::core::objectmodel::BaseObject * m_sofa_object;//do not increment counter of SPtr in sofa ==> everithing will be delete as soon as the sofa object disapears
};


template<class SOFA_TYPE>
class AssistSofaObject : public virtual BaseAssistSofaObject, public SOFA_TYPE {
public:

    typedef AssistSofaObject<SOFA_TYPE> ASSIST_SOFA;

    SOFA_ABSTRACT_CLASS(SOFA_TEMPLATE(AssistSofaObject,SOFA_TYPE),SOFA_TYPE);

    sofa::core::objectmodel::BaseObject * getSofa() override { return this; }

    const char * getName() const override { return SOFA_TYPE::getName().c_str(); }

    std::string getPath() override {
        return getPath();
    };

    const std::string getPath() const override {
        return this->getContext()->getRootContext()->getName() + "." + this->getPathName();
    }

    core::BaseConnectable* getConnectable(const std::string & data_name) {
        auto it_sofa = getDataAliases().find(data_name);
        if (it_sofa != getDataAliases().cend()) {
            return toAssist(it_sofa->second);
        }
#ifdef NOINPUT
        auto it = getConnectableIterator();
        while (!it->end()) {
            core::BaseConnectable * pin = it->get();
            if (pin->getName() == data_name) return pin;
            it->next();
        }
#endif
        // if (auto res = getInputLink(data_name)) return res;
        // if (auto res = getOutputLink(data_name)) return res;
        // if (auto res = getInOutputLink(data_name)) return res;
        // if (auto res = getOutputSignal(data_name)) return res;
        // if (auto res = getDataListInput(data_name)) return res;
        // if (auto res = getDataOut(data_name)) return res;

        std::cerr << "Cannot find data " << data_name << " in " << getName() << std::endl;
        return NULL;
    }

    std::string getClassName() const override { return SOFA_TYPE::getClassName(); }

    std::string getPathName() const override { return SOFA_TYPE::getPathName(); }
};

static inline BaseAssistSofaObject * toAssist(sofa::core::objectmodel::BaseObject::SPtr obj) {
    auto res = sofa::core::objectmodel::SPtr_dynamic_cast<BaseAssistSofaObject>(obj);
    if (res) return res.get();

    for (auto it=obj->getSlaves().cbegin();it!=obj->getSlaves().cend();it++) {
        if (auto res = sofa::core::objectmodel::SPtr_dynamic_cast<BaseAssistSofaObject>(*it)) {
            return res.get();
        }
    }

    SofaObject * new_obj = new SofaObject(obj.get());
    obj->addSlave(new_obj);
    return new_obj;
}

static inline BaseAssistSofaObject * toAssist(sofa::core::objectmodel::BaseObject * obj) {
    if (obj == NULL) return NULL;

    auto res = dynamic_cast<BaseAssistSofaObject *>(obj);
    if (res) return res;

    auto & slaves = obj->getSlaves();
    for (auto it=slaves.cbegin();it!=slaves.cend();it++) {
        if (auto res = sofa::core::objectmodel::SPtr_dynamic_cast<BaseAssistSofaObject>(*it)) {
            return res.get();
        }
    }

    SofaObject * new_obj = new SofaObject(obj);
    obj->addSlave(new_obj);
    return new_obj;
}

}

