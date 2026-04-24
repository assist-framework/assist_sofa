#pragma once

#include <sofa/core/objectmodel/BaseData.h>
#include <assist/core/model/Context.h>
#include <boost/intrusive_ptr.hpp>
#include <assist/sofaplugin/SofaRoot.h>

namespace assist::sofaplugin {

class AssistSofaObjectWrapper : public virtual core::BaseConnectableOwner, public virtual core::InternalDataOwner, public virtual core::ParamsContainer {
protected:
    core::InternalDataContainer m_internalData;

public:

    typedef boost::intrusive_ptr<AssistSofaObjectWrapper> SPtr;

    AssistSofaObjectWrapper()
    : m_internalData(this)
    {}

    virtual ~AssistSofaObjectWrapper() {}

    virtual sofa::core::objectmodel::BaseObject * getSofa() const = 0;

    virtual std::string getClassName() const = 0;

    virtual const char * getName() const override = 0;

    virtual Iterable<core::BaseConnectable> getConnectable() const { return getSofaConnectable(); }

    Iterable<core::BaseConnectable> getSofaConnectable() const;

    Iterable<core::Connection> getConnections() const {
        std::vector<core::Connection> connections;
        for (auto c : this->getConnectable()) {
            for (auto c_to : c->connectedTo()) {
                connections.push_back({c,c_to});
            }
        }

        if (!connections.empty()) return core::makeContainerIterable<core::Connection>(std::move(connections));
        else return core::makeEmptyIterable<core::Connection>();
    }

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

    core::ContainerContext * getContainerContext() const override {
        if (auto ctx = dynamic_cast<SofaRoot*>(getSofa()->getContext()->getRootContext())) return ctx->getContainerContext();
        std::cout << "CANNOT FIND Sofa ROOT" << std::endl;
        return core::Context::getRootContext();
    }

    virtual bool isChild(core::BaseConnectableOwner * o) {
        return o == this;
    }

};

class SofaObject : public virtual AssistSofaObjectWrapper, public virtual sofa::core::objectmodel::BaseObject {
public:

    SOFA_CLASS(SofaObject,sofa::core::objectmodel::BaseObject);

    SofaObject(sofa::core::objectmodel::BaseObject * obj)
    : AssistSofaObjectWrapper()
    , m_sofa_object(obj) {}

    sofa::core::objectmodel::BaseObject * getSofa() const override { return m_sofa_object; }

    const char * getName() const override { return m_sofa_object->getName().c_str(); }

    std::string getClassName() const override { return m_sofa_object->getClassName(); }

    core::BaseConnectable * getConnectable(const std::string & name) override;

    void object_added_in_sofa() override {
        getSofa()->setName(assist::core::Context::getRootContext()->makeUniqueName(getClassName()));
    }

private:
    sofa::core::objectmodel::BaseObject * m_sofa_object;//do not increment counter of SPtr in sofa ==> everithing will be delete as soon as the sofa object disapears
};

class BaseAssistInSofaObject : public virtual AssistSofaObjectWrapper,
                               public virtual core::ParamsContainer,
                               public virtual core::BaseLinkContainer,
                               public virtual core::TaskContainer,
                               public virtual core::SignalContainer {
public:

    BaseAssistInSofaObject()
    : AssistSofaObjectWrapper()
    , core::BaseLinkContainer()
    , core::TaskContainer()
    , core::SignalContainer()
    {}

    core::BaseConnectable * getConnectable(const std::string & name) override;

    void object_added_in_sofa() override {
        getSofa()->setName(assist::core::Context::getRootContext()->makeUniqueName(getClassName()));
        for(auto task : getTasks()) {
            task->finalize_policy(task);
        }
    }

    core::ContainerContext * getContainerContext() const override {
        SofaRoot * assist_root = dynamic_cast<SofaRoot*>(getSofa()->getContext()->getRootContext());
        if (! assist_root) return NULL;
        return assist_root->getContainerContext();
    }

    Iterable<core::BaseConnectable> getConnectable() const override {
        auto res = core::makeMultiIterable<core::BaseConnectable>();
        res.add(getSofaConnectable());
        res.add(getConnectableParams());
        res.addContainer(m_links);
        res.addContainer(m_data_out);

        for (unsigned i=0;i<getTasks().size();i++) {
            auto task = getTasks()[i];

            auto input = task->get_inputs();
            res.addFilter(std::move(input),[](core::BaseTaskInput * in) { return dynamic_cast<core::BaseConnectable*>(in); });

            auto out_signals = task->getOutputSignals();
            res.addTransform(std::move(out_signals),[](core::BaseSignalOut* s) { return s; });
        }

        return res;
    }

    bool isChild(core::BaseConnectableOwner * o) override {
        if (o == this) return true;
        for (auto t : getTasks()) {
            if (o == t) return true;
        }
        return false;
    }

};


template<class SOFA_TYPE>
class AssistSofaObject : public virtual BaseAssistInSofaObject, public SOFA_TYPE {
public:

    typedef AssistSofaObject<SOFA_TYPE> ASSIST_SOFA;

    SOFA_ABSTRACT_CLASS(SOFA_TEMPLATE(AssistSofaObject,SOFA_TYPE),SOFA_TYPE)

    AssistSofaObject()
    : BaseAssistInSofaObject()
    , SOFA_TYPE() {}

    sofa::core::objectmodel::BaseObject * getSofa() const override { return (sofa::core::objectmodel::BaseObject *) this; }

    const char * getName() const override { return SOFA_TYPE::getName().c_str(); }

    std::string getClassName() const override { return core::helper::NameDecoder::decodeClassName(getTypeInfo()); }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

};


template<class SOFA_TYPE>
class AssistTaskSofaObject : public virtual BaseAssistInSofaObject,
                             public virtual core::BaseLocalTask,
                             public SOFA_TYPE {
public:

    typedef AssistSofaObject<SOFA_TYPE> ASSIST_SOFA;

    SOFA_ABSTRACT_CLASS(SOFA_TEMPLATE(AssistTaskSofaObject,SOFA_TYPE),SOFA_TYPE)

    AssistTaskSofaObject()
    : BaseAssistInSofaObject()
    , SOFA_TYPE() {
        register_task(this);
    }

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    virtual ~AssistTaskSofaObject() {
        destroySentinelle();
    }

    sofa::core::objectmodel::BaseObject * getSofa() const override { return (sofa::core::objectmodel::BaseObject *) this; }

    const char * getHelp() const override { return core::ObjectFactory::getObjectDescription(this); }

    const char * getName() const override { return SOFA_TYPE::getName().c_str(); }

    std::string getClassName() const override { return core::helper::NameDecoder::decodeClassName(getTypeInfo()); }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    unsigned execID() override { return 0; }

    BaseConnectableOwner * getConnectableOwner() const override { return (BaseConnectableOwner *) this; }

};

}

