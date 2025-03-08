#pragma once

#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/objectmodel/BaseContext.h>
#include <sofa/core/objectmodel/Context.h>

#include <assist/core/model/links/Params.h>
#include <assist/core/Context.h>

namespace assist::sofaplugin {

class BaseSofaObjectWrapper : public core::BaseLinkContainer, public core::LocalTask::TaskContainer, public core::DataContainer, public core::InternalDataOwner  {
private:
    std::vector<std::shared_ptr<core::BaseConnectable> > m_links;
    core::InternalDataContainer m_internalData;

public:
    typedef std::shared_ptr<BaseSofaObjectWrapper> SPtr;
    typedef std::weak_ptr<BaseSofaObjectWrapper> WPtr;

    BaseSofaObjectWrapper()
    : m_internalData(this) {}

    virtual ~BaseSofaObjectWrapper() {}

    virtual bool isValid() = 0;

    virtual size_t getId() const { return (size_t) this; }

    virtual void registerConnectable(core::BaseConnectable* ) {}

    virtual void unregisterConnectable(core::BaseConnectable * ) {}

    virtual void notify_connection(core::BaseConnectable * ,core::BaseConnectable * ) {}

    virtual void notify_disconnection(core::BaseConnectable * ,core::BaseConnectable * ) {}

    virtual core::InternalDataContainer & internalData() { return m_internalData; }

    virtual const std::string getClassName() const = 0;

    virtual const std::string & getName() const = 0;



};

template<class SOFA>
class SofaObjectWrapper : public BaseSofaObjectWrapper {
public:

    SofaObjectWrapper(sofa::core::objectmodel::BaseObject * obj)
    : m_sofa_ptr(dynamic_cast<SOFA*>(obj)) {}

    bool isValid() { return m_sofa_ptr != NULL; }

    const std::type_info & getTypeInfo() const override { return typeid(*m_sofa_ptr); }

    const std::string & getName() const override { return m_sofa_ptr->getName(); }

    const std::string getClassName() const override { return m_sofa_ptr->getClassName(); }

protected:

    SOFA * m_sofa_ptr;
};


class SofaObject : public core::TaskNode, public sofa::core::objectmodel::DDGNode {
private:
    sofa::core::objectmodel::BaseObject::SPtr m_sofa_reference;
    sofa::core::objectmodel::BaseObject* m_sofa_pointer;

public:
    typedef std::shared_ptr<SofaObject> SPtr;
    typedef std::weak_ptr<SofaObject> WPtr;

    SofaObject(sofa::core::objectmodel::BaseObject * obj)
    : TaskNode()
//    , d_sofa_object(initLink(&d_sofa_object,"root","root of sofa"), this)
    , m_deleting(false)
    , m_shared_loaded(NULL) {
        bool take_reference = obj->getContext() == sofa::core::objectmodel::Context::getDefault();

        m_from_sofa = false;
        if (take_reference) {
            m_sofa_reference = obj;
            m_sofa_pointer = NULL;
        } else {
            m_sofa_reference = NULL;
            m_sofa_pointer = obj;
//            m_from_sofa = true;
        }

        // unregisterConnectable(&d_name);
        // unregisterConnectable(&d_printLog);
    }

    void init() {
        sofa::core::objectmodel::DDGNode::addInput(&getSofaObject()->name);
    }

    void setFromSofa() {
        m_from_sofa = true; // no svae
//        updateId();
    }

    virtual ~SofaObject() {
        m_deleting = true; // start delete from assist
    }

    inline size_t getSofaId() const {
        return BaseNode::getId();
    }

    /// Notify links that the DGNode has been modified
    void notifyEndEdit() override {
        setAssistName(getSofaObject());
    }

    void updateId() {
        core::Context::getRootContext()->setId(this,getSofaId());
    }

    bool canCast(const std::type_info & info) const override {
        if (core::BaseNode::canCast(info)) return true;
        return core::helper::AbiCast::can_dynamic_cast(typeid(*getSofaObject()),info);
    }

    void * cast(const std::type_info & info) override {
        if (auto *res  = core::BaseNode::cast(info)) return res;
        return core::helper::AbiCast::abi_dynamic_cast(getSofaObject(),typeid(sofa::core::objectmodel::BaseObject),info);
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
            core::Context::getRootContext()->delNode(this);
        }
    }

    sofa::core::objectmodel::BaseObject * getSofaObject() const {
        if (m_sofa_pointer) return m_sofa_pointer;
        return m_sofa_reference.get();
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
//        if (setSofaLink(name,value)) return;

//        serr << "Error data = '" << name << "' does not exist nor in sofa nor in assist" << sendl;
    }

    bool setSofaParam(const std::string & name, const std::string & value) {
        //If it's not a known parameter seach in sofa
        auto * data = getSofaData(name);
        if (data == NULL) return false;

        data->read(value);
        return true;
    }

    bool isFromSofa() { return m_from_sofa; }

    inline void save_object(core::helper::TreeElement::SPtr node) override {
//        if (isFromSofa()) return;
//        core::TaskNode::save_object(component);

        assist::core::helper::TreeElement::SPtr component = assist::core::helper::TreeElement::create(getClassName());

        //Do output links
        for (auto itd=getParams().cbegin();itd!=getParams().cend();itd++) {
            auto d = (*itd);
            d->save(component);
            // d->save_connection(component);
        }

        //Do input links
        for (auto itd=getInputLinks().cbegin();itd!=getInputLinks().cend();itd++) {
            auto d = (*itd);
            d->save_connection(component);
        }

        //Do output links
        for (auto itd=getOutputLinks().cbegin();itd!=getOutputLinks().cend();itd++) {
            auto d = (*itd);
            d->save_connection(component);
        }

        //Do output links
        for (auto itd=getInOutputLinks().cbegin();itd!=getInOutputLinks().cend();itd++) {
            auto d = (*itd);
            d->save_connection(component);
        }

        //Do output links
        for (auto itd=getDataListInput().cbegin();itd!=getDataListInput().cend();itd++) {
            auto d = (*itd);
            d->save_connection(component);
        }

        //Do output links
        for (auto itd=getInputSignals().cbegin();itd!=getInputSignals().cend();itd++) {
            auto d = (*itd);
            d->save_connection(component);
        }

        //Do output links
        // for (auto itd=getOutputSignals().cbegin();itd!=getOutputSignals().cend();itd++) {
        //     auto d = (*itd);
        //     d->save_connection(component);
        // }

        if (!isFromSofa() || component->childs().size() || component->attributes().size()) {
            component->setAttribute("id",getId());
            node->insertEndChild(component);
        }
    }

//    void save_sofa_connection(core::helper::TreeElement::SPtr node) {
//        assist::core::helper::TreeElement::SPtr component = assist::core::helper::TreeElement::create(getClassName());

//        if (getAssistContext() == NULL && getGroupId()!=0) {
//            component->setAttribute("group",getGroupId());
//        }

//        //Do output links
//        for (auto itd=getParams().cbegin();itd!=getParams().cend();itd++) {
//            auto d = (*itd);
//            d->save(component);
//            d->save_connection(component);
//        }

//        //Do input links
//        for (auto itd=getInputLinks().cbegin();itd!=getInputLinks().cend();itd++) {
//            auto d = (*itd);
//            d->save_connection(component);
//        }

//        //Do output links
//        for (auto itd=getOutputLinks().cbegin();itd!=getOutputLinks().cend();itd++) {
//            auto d = (*itd);
//            d->save_connection(component);
//        }

//        //Do output links
//        for (auto itd=getInOutputLinks().cbegin();itd!=getInOutputLinks().cend();itd++) {
//            auto d = (*itd);
//            d->save_connection(component);
//        }

//        //Do output links
//        for (auto itd=getDataListInput().cbegin();itd!=getDataListInput().cend();itd++) {
//            auto d = (*itd);
//            d->save_connection(component);
//        }

//        //Do output links
//        for (auto itd=getInputSignals().cbegin();itd!=getInputSignals().cend();itd++) {
//            auto d = (*itd);
//            d->save_connection(component);
//        }

//        //Do output links
//        for (auto itd=getOutputSignals().cbegin();itd!=getOutputSignals().cend();itd++) {
//            auto d = (*itd);
//            d->save_connection(component);
//        }

//        if (component->childs().size() || component->attributes().size()) {
//            component->setAttribute("id",getId());
//            node->insertEndChild(component);
//        }
//    }

    const std::type_info& getTypeInfo() const override {
        return typeid(*getSofaObject());
    }

    void load_object(core::helper::TreeElement::SPtr node) override {
        for (auto it=node->attributes().cbegin();it!=node->attributes().cend();it++) {
            if (it->first == "classname") continue;
            else if (it->first == "template") continue;
            else if (it->first == "id") continue;
            else setAttribute(it->first,it->second);
        }
    }

    core::BaseConnectable * getConnectable(const std::string & name, const std::string & /*type*/) override {
        // if (auto l = getParam(name).lock()) return l.getd();
        return NULL;
    }

private://must be defined befor dataout
    bool m_deleting,m_from_sofa;

    core::helper::TreeElement::SPtr m_shared_loaded;

    void releaseReference() {
        if (m_sofa_pointer) return;

        m_sofa_pointer = m_sofa_reference.get();
        m_sofa_reference = NULL;

        setAssistName(getSofaObject());
    }

    void takeReference() {
        if (m_sofa_pointer == NULL) return;

        m_sofa_reference = m_sofa_pointer;
        m_sofa_pointer = NULL;

        setAssistName(getSofaObject());
    }

    void setAssistName(sofa::core::objectmodel::BaseObject * sofa) {
        d_name.setValue(sofa->getName());

        if (m_shared_loaded) {
            m_shared_loaded->setAttribute("name",this->getName());
        }

        updateId();
    }
};

}
