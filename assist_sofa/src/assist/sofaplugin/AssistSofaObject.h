#pragma once

#include <sofa/core/objectmodel/BaseData.h>
#include <assist/core/model/Context.h>
#include <boost/intrusive_ptr.hpp>
#include <sofa/core/objectmodel/BaseComponent.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>

namespace assist::sofaplugin {

class AssistSofaObjectWrapper : public virtual core::BaseConnectableOwner, public virtual core::InternalDataOwner, public virtual core::ParamsContainer, public virtual core::BaseLinkContainer {
protected:
    core::InternalDataContainer m_internalData;

public:
    struct accessor {
        accessor(AssistSofaObjectWrapper * o) : owner(o) {}

        sofa::core::objectmodel::BaseObject * getSofa() {
            return owner->getSofa();
        }
        sofa::core::objectmodel::BaseObject * getSofa() const {
            return owner->getSofa();
        }

    private:
        AssistSofaObjectWrapper * owner;
    };
    DataOut<accessor> l_accessor;

    typedef boost::intrusive_ptr<AssistSofaObjectWrapper> SPtr;

    AssistSofaObjectWrapper()
    : m_internalData(this)
    , l_accessor(_init(accessor(this), "accessor", "Accessor providing access to the SofaObject."))
    , m_is_dynamic(true)
    {}

    virtual ~AssistSofaObjectWrapper() {}

    virtual sofa::core::objectmodel::BaseObject * getSofa() const = 0;

    virtual std::string getClassName() const = 0;

    const char * getName() const override { return getSofa()->getName().c_str(); }

    core::ContainerContext * getContainerContext() const override;

    virtual Iterable<core::BaseConnectable> getConnectable() const { 
        return core::makeMultiIterable<core::BaseConnectable>()
            .add(core::makeSingleIterable<core::BaseConnectable>(&l_accessor))
            .add(getSofaConnectable()); 
    }

    virtual Iterable<core::BaseConnectable> getSofaConnectable() const = 0;

    void getConnections(std::vector<core::Connection> & connections) const {
        for (auto c : this->getConnectable()) {
            for (auto c_to : c->connectedTo()) {
                connections.push_back({c,c_to});
            }
        }
    }

    const sofa::type::vector<sofa::core::objectmodel::BaseData*> & getDataFields() { return getSofa()->getDataFields(); }

    const std::multimap<std::string, sofa::core::objectmodel::BaseData*>& getDataAliases() { return getSofa()->getDataAliases(); }

    const sofa::type::vector<sofa::core::objectmodel::BaseLink*> & getLinks() { return getSofa()->getLinks(); }

    const std::multimap<std::string, sofa::core::objectmodel::BaseLink*>& getLinkAliases() { return getSofa()->getLinkAliases(); }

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

    virtual bool isChild(core::BaseConnectableOwner * o) { return o == this; }

    bool isDynamicCreation() { return m_is_dynamic; }

    void setUserCreated() { m_is_dynamic = false; }

protected:
    bool m_is_dynamic;
};

class BaseAssistInSofaObject : public virtual AssistSofaObjectWrapper,
                               public virtual core::ParamsContainer,
                               public virtual core::BaseLinkContainer,
                               public virtual core::TaskContainer,
                               public virtual core::SignalContainer {
public:

    BaseAssistInSofaObject()
    : core::BaseLinkContainer()
    , AssistSofaObjectWrapper()
    , core::TaskContainer()
    , core::SignalContainer()
    {}

    void object_added_in_sofa() override {
        getSofa()->setName(assist::core::Context::getRootContext()->makeUniqueName(getClassName()));
        for(auto task : getTasks()) {
            task->finalize_policy(task);
        }
    }

    Iterable<core::BaseConnectable> getSofaConnectable() const override {
        return core::makeFilterIterable<core::BaseConnectable>(getSofa()->getDataFields(),[](sofa::core::objectmodel::BaseData* data) {
                            return sofaplugin::toAssistData(data);
                        });
    }

    Iterable<core::BaseConnectable> getConnectable() const override {
        auto res = core::makeMultiIterable<core::BaseConnectable>();
        res.add(getSofaConnectable());
        res.add(getConnectableParams());
        res.addContainer(m_input_links);
        res.addContainer(m_output_links);
        res.addContainer(m_inout_links);
        res.addContainer(m_list_input);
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

    std::string getClassName() const override { return core::helper::NameDecoder::decodeClassName(typeid(SOFA_TYPE)); }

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

    std::string getClassName() const override { return core::helper::NameDecoder::decodeClassName(typeid(*this)); }

    unsigned execID() override { return 0; }

    core::BaseConnectableOwner * getConnectableOwner() const override { return (core::BaseConnectableOwner*) this; }

};

}

