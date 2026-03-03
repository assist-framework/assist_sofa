#pragma once

#include <sofa/core/objectmodel/BaseData.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <assist/core/model/Context.h>
#include <boost/intrusive_ptr.hpp>
#include <assist/sofaplugin/SofaRoot.h>

namespace assist::sofaplugin {

class BaseAssistSofaWrapper : public virtual core::InternalDataOwner {
protected:
    core::InternalDataContainer m_internalData;

public:

    typedef boost::intrusive_ptr<BaseAssistSofaWrapper> SPtr;

    BaseAssistSofaWrapper()
    : m_internalData(this)
    {}

    virtual ~BaseAssistSofaWrapper() {}

    virtual sofa::core::objectmodel::BaseObject * getSofa() const = 0;

    virtual std::string getClassName() const = 0;

    virtual std::string getPathName() const = 0;

    virtual const char * getName() const = 0;

    const sofa::type::vector<sofa::core::objectmodel::BaseData*> & getDataFields() { return getSofa()->getDataFields(); }

    const std::multimap<std::string, sofa::core::objectmodel::BaseData*>& getDataAliases() { return getSofa()->getDataAliases(); }

    const sofa::type::vector<sofa::core::objectmodel::BaseLink*> & getLinks() { return getSofa()->getLinks(); }

    const std::multimap<std::string, sofa::core::objectmodel::BaseLink*>& getLinkAliases() { return getSofa()->getLinkAliases(); }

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

    virtual void object_added_in_sofa() = 0;

    virtual core::BaseConnectable * getConnectable(const std::string & name) = 0;
};

class SofaObject : public virtual BaseAssistSofaWrapper, public virtual sofa::core::objectmodel::BaseObject {
public:

    SOFA_CLASS(SofaObject,sofa::core::objectmodel::BaseObject);

    SofaObject(sofa::core::objectmodel::BaseObject * obj)
    : BaseAssistSofaWrapper()
    , m_sofa_object(obj) {}

    sofa::core::objectmodel::BaseObject * getSofa() const override { return m_sofa_object; }

    const char * getName() const override { return m_sofa_object->getName().c_str(); }

    std::string getClassName() const override { return m_sofa_object->getClassName(); }

    std::string getPathName() const override { return m_sofa_object->getPathName(); }

    core::BaseConnectable * getConnectable(const std::string & name) override {
        auto data = findSofaData(name);
        if (data) return toAssist(data);

        return NULL;
    }

    void object_added_in_sofa() override {
        getSofa()->setName(assist::core::Context::getRootContext()->makeUniqueName(getClassName()));
    }

private:
    sofa::core::objectmodel::BaseObject * m_sofa_object;//do not increment counter of SPtr in sofa ==> everithing will be delete as soon as the sofa object disapears
};

class BaseAssistInSofaObject : public virtual BaseAssistSofaWrapper,
                               public virtual core::ParamsContainer,
                               public virtual core::BaseLinkContainer,
                               public virtual core::TaskContainer,
                               public virtual core::SignalContainer {
public:

    BaseAssistInSofaObject()
    : BaseAssistSofaWrapper()
    , core::BaseLinkContainer()
    , core::TaskContainer()
    , core::SignalContainer()
    {}

    core::BaseConnectable * getConnectable(const std::string & name) override {
        auto data = findSofaData(name);
        if (data) return toAssist(data);

        for (auto it=getParams().cbegin();it!=getParams().cend();it++) {
            if ((*it)->getName() == name) {
                if (auto c = (*it)->getConnectable())
                    return c;
            }
        }
        for (auto it=core::BaseLinkContainer::getLinks().cbegin();it!=core::BaseLinkContainer::getLinks().cend();it++) if ((*it)->getName() == name) return *it;
        for (auto it=getDataOuts().cbegin();it!=getDataOuts().cend();it++) if ((*it)->getName() == name) return *it;

        for (unsigned i=0;i<getTasks().size();i++) {
            auto task = getTasks()[i];
            for (auto it=task->getOutputSignals().cbegin();it!=task->getOutputSignals().cend();it++) if ((*it)->getName() == name) return *it;
        }

        return NULL;
    }

    void object_added_in_sofa() override {
        getSofa()->setName(assist::core::Context::getRootContext()->makeUniqueName(getClassName()));
        for(auto task : getTasks()) {
            task->finalize_policy(task);
        }
    }

    std::string getConnectablePath(const std::string & c_name) const override {
        SofaRoot * assist_root = dynamic_cast<SofaRoot*>(getSofa()->getContext()->getRootContext());
        if (! assist_root) return c_name;

        return assist_root->getConnectablePath(getSofa()->getPathName() + "." + c_name);
    }

    core::ContainerContext * getContainerContext() const override {
        SofaRoot * assist_root = dynamic_cast<SofaRoot*>(getSofa()->getContext()->getRootContext());
        if (! assist_root) return NULL;
        return assist_root->getContainerContext();
    }

};


template<class SOFA_TYPE>
class AssistSofaObject : public virtual BaseAssistInSofaObject, public SOFA_TYPE {
public:

    typedef AssistSofaObject<SOFA_TYPE> ASSIST_SOFA;

    SOFA_ABSTRACT_CLASS(SOFA_TEMPLATE(AssistSofaObject,SOFA_TYPE),SOFA_TYPE);

    AssistSofaObject()
    : BaseAssistInSofaObject()
    , SOFA_TYPE() {}

    sofa::core::objectmodel::BaseObject * getSofa() const override { return (sofa::core::objectmodel::BaseObject *) this; }

    const char * getName() const override { return SOFA_TYPE::getName().c_str(); }

    std::string getPath() const override {
        return this->getContext()->getRootContext()->getName() + "." + this->getPathName();
    }

    std::string getClassName() const override { return core::helper::NameDecoder::decodeClassName(getTypeInfo()); }

    std::string getPathName() const override { return SOFA_TYPE::getPathName(); }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

};


template<class SOFA_TYPE>
class AssistTaskSofaObject : public virtual BaseAssistInSofaObject,
                             public virtual core::BaseLocalTask,
                             public SOFA_TYPE {
public:

    typedef AssistSofaObject<SOFA_TYPE> ASSIST_SOFA;

    SOFA_ABSTRACT_CLASS(SOFA_TEMPLATE(AssistTaskSofaObject,SOFA_TYPE),SOFA_TYPE);

    AssistTaskSofaObject()
    : BaseAssistInSofaObject()
    , SOFA_TYPE() {
        register_task(this);
    }

    sofa::core::objectmodel::BaseObject * getSofa() const override { return (sofa::core::objectmodel::BaseObject *) this; }

    const char * getHelp() const override { return core::ObjectFactory::getObjectDescription(this); }

    const char * getName() const override { return SOFA_TYPE::getName().c_str(); }

    std::string getPath() const override {
        return this->getContext()->getRootContext()->getName() + "." + this->getPathName();
    }

    std::string getClassName() const override { return core::helper::NameDecoder::decodeClassName(getTypeInfo()); }

    std::string getPathName() const override { return SOFA_TYPE::getPathName(); }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    unsigned execID() override { return 0; }

    core::TaskContainer * getTaskContainer() override { return this; }

};

}

