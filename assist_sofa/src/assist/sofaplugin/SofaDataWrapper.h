#pragma once

#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/objectmodel/BaseContext.h>
#include <sofa/core/objectmodel/Context.h>

#include <assist/core/model/Base.h>
#include <assist/core/model/links/DataOut.h>
#include <sofa/defaulttype/typeinfo/NameOnlyTypeInfo.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/model/TaskEvent.h>
#include <assist/core/model/TaskPolicy.h>
#include <assist/core/factory/TypeConvFactory.h>

namespace assist::sofaplugin {

//class SofaLink : public core::BaseParameter {
//public:

//    typedef std::shared_ptr<SofaLink> SPtr;

//    SofaLink(const BaseInitParams & init,sofa::core::objectmodel::BaseLink * d)
//    : BaseParameter(init)
//    , m_link(d)
//    , m_internalData(this)
//    , m_nmodifs(0) {}

////    bool hasData(const BaseDataContainer * d) override { return d==this; }

//    void add_task_on_event(const std::type_info & info, core::Base * i,core::LocalTask* t) override {
//        core::BaseDataContainer::add_task_on_event(info,i,t);
//    }

//    void del_task_on_event(const std::type_info & info, core::Base * i,core::LocalTask* t) override {
//        core::BaseDataContainer::del_task_on_event(info,i,t);
//    }

//    const std::string & getName() const override {
//        return m_link->getName();
//    }

//    std::string getValueString() const override {
//        return m_link->getLinkedPath();
//    }

//    void setValueString(const char * str) override {
//        m_link->read(str);
//    }

//    const void * getValueVoid() const override {
//        return (const void*) m_link;
//    }

//    void * beginEditVoid() override {
//        return (void*) m_link;
//    }

//    long getNumberOfModification() const override {
//        return m_nmodifs;
//    }

//    core::InternalDataContainer & internalData() override { return m_internalData; }

//    const std::type_info& getTypeInfo() const {
//        return typeid(*m_link);
//    }

//    void endEdit() override {
////        m_data->endEditVoidPtr();
//        m_nmodifs++;
//        signal_modification.notify_event(this);
//    }

//private:
//    sofa::core::objectmodel::BaseLink * m_link;
//    core::InternalDataContainer m_internalData;
//    unsigned m_nmodifs;
//};


class SofaDataOut : public virtual core::BaseParameter, public virtual core::BaseDataLink, public sofa::core::objectmodel::DDGNode {
public:

    typedef std::shared_ptr<SofaDataOut> SPtr;


    //This is a small wrapper when a data is connected to sofa
    //The problem is that a sofa_data vaue is updated when the parent of the data is updated
    //There is a mechanism in the sofa engine that in sofa that performs the copy when the data is dirty
    //In our case we wan to perform the copy chen an asist data is modified
    //However, since we don't know the real type, we cannot used directly the copy
    //Therefore, when the pin is connected to an assist_data we create this wrapper that returns values from assist
    //Then we can simply put this wrapper as parent of the connected data
    //In this case sofa will take care of the update of the data (from void*)
    class AssistSofaDataWrapper : public sofa::core::objectmodel::BaseData, public assist::core::DeleteListener {
    public:

        typedef std::shared_ptr<AssistSofaDataWrapper> SPtr;

        AssistSofaDataWrapper(SofaDataOut * owner,core::BaseDataContainer * d,const sofa::defaulttype::AbstractTypeInfo* type,const std::string& helpMsg, DataFlags flags = FLAG_DEFAULT)
        : sofa::core::objectmodel::BaseData(helpMsg,flags)
        , m_owner(owner)
        , m_assist_data(d)
        , m_typeinfo(type) {
            d->addListner(this);
        }

        //these function should never be called
        virtual bool read(const std::string& /*value*/) { return false; }

        void printValue(std::ostream& os) const { os << getValueString(); }

        virtual std::string getValueString() const { return m_assist_data->getValueString(); }

        virtual std::string getDefaultValueString() const { return m_assist_data->getValueString(); }

        virtual std::string getValueTypeString() const { return m_assist_data->getTypeInfo().name(); }

        virtual const sofa::defaulttype::AbstractTypeInfo* getValueTypeInfo() const { return m_typeinfo; }

        virtual bool doCopyValueFrom(const BaseData* /*parent*/) { return false; }

        virtual bool doSetValueFromLink(const BaseData* /*parent*/) { return false; }

        virtual bool doIsExactSameDataType(const BaseData* parent) { return *parent->getValueTypeInfo()->type_info() == *m_typeinfo->type_info(); }

        virtual const void* doGetValueVoidPtr() const { return m_assist_data->getValueVoid(); }

        virtual void* doBeginEditVoidPtr() { return m_assist_data->beginEditVoid(); }

        virtual void doEndEditVoidPtr() { return m_assist_data->endEdit(); }

        core::BaseDataContainer * getAssistData() { return m_assist_data; }

        void notify_deleted(BaseConnectable *) override {
            m_owner->delDataInput();
        }
    private:
        SofaDataOut * m_owner;
        core::BaseDataContainer * m_assist_data;
        const sofa::defaulttype::AbstractTypeInfo* m_typeinfo;
    };


    SofaDataOut(core::TaskNode * c,sofa::core::objectmodel::BaseData * d)
    : core::BaseParameter(core::BaseParameter::BaseInitParams(d->getName(),d->getHelp(),c))
    , core::BaseDataLink(core::BaseLink::InitLink(d->getName(),d->getHelp(),c))
    , m_data(d)
    , m_internalData(this)
    , m_nmodifs(0)
    , m_caster(core::helper::CanCast::create(*d->getValueTypeInfo()->type_info()))
    , m_task_update(c,"update_sofa",[this](core::TaskEvent*) { update_from_assist(); })
    , m_link_assist(NULL)
    {
        sofa::core::objectmodel::DDGNode::addInput(m_data);
        m_data->addOutput(this);
    }

    bool canAddInput(BaseConnectable * l) override {
        return m_caster->canCast(l->getTypeInfo());
    }

    bool canAddOutput(BaseConnectable * l) override {
        return m_caster->canCast(l->getTypeInfo());
    }

    void update_from_assist() {
        if (m_link_assist == NULL) return;

        m_data->setDirtyValue();
        m_nmodifs++;
        signal_modification.notify_event(this);
    }

    BaseDataContainer * getLinked() const override {
        if (! m_data->parentData.isSet()) return NULL;

        if (m_link_assist) {
            return m_link_assist->getAssistData();
        }

        // A SofaDataOut is added as output of the parent data
        // We search in the input of the connected data if we find an assist type
        // If we ind it, it is the core::BaseDataContainer on which we have to draw a connection

        //target is the pointer of the parent data
        sofa::core::objectmodel::BaseData * target = m_data->parentData.getTarget();
        for (auto it=target->getOutputs().cbegin();it!=target->getOutputs().cend();it++) {
            if (SofaDataOut * c = dynamic_cast<SofaDataOut *>(*it)) {
                return c;
            }
        }

        return NULL;
    }

    bool isConnected() const override {
        return m_data->parentData.isSet() || m_link_assist!=NULL;
    }

    void addDataOutput(BaseDataContainer * ) override {}

    void addDataInput(BaseDataContainer * l) override {
        if (l==NULL) return;

        delDataInput();

        if (SofaDataOut * sofa = dynamic_cast<SofaDataOut*>(l)) {
//            doDisconnect(m_link_assist);
            m_data->setParent(sofa->getData());
        } else if (canAddInput(l)) {
            m_link_assist = AssistSofaDataWrapper::SPtr(new AssistSofaDataWrapper(this,l,m_data->getValueTypeInfo(),"assist wrapper"));
            l->add_task_on_event(typeid(core::TaskEvent_Modification),this,&m_task_update);
            m_data->setParent(m_link_assist.get());
        }
    }

    void delDataInput(BaseDataContainer * = NULL) override {
        m_data->parentData.unSet();
        if (m_link_assist) {
            m_link_assist->getAssistData()->del_task_on_event(typeid(core::TaskEvent_Modification),this,&m_task_update);
            m_link_assist = NULL;
        }
    }

    void delDataOutput(BaseDataContainer * = NULL) override {}

    void getInput(std::vector<BaseConnectable *> & c) const override {
        if (getLinked()) c.push_back(getLinked());
    }

    void getOutput(std::vector<BaseConnectable *> & ) const override {}

    bool hasInput() const override { return getLinked(); }

    bool hasOutput() const override { return false; }

    void notify_deleted(BaseConnectable * l) override {
        BaseConnectableLink::delInput(l);
        BaseConnectableLink::delOutput(l);
    }

    bool isValid() const override { return true; }

    const std::string & getHelp() const override {
        return m_data->getHelp();
    }

    virtual ~SofaDataOut() {
        delDataInput();
        delDataOutput();
        sofa::core::objectmodel::DDGNode::delOutput(m_data);
    }

    /// Notify links that the DGNode has been modified
    void notifyEndEdit() override {
        m_data->setDirtyValue();
        m_nmodifs++;
        signal_modification.notify_event(this);
    }

//    bool hasData(const BaseDataContainer * d) override { return d==this; }

    void add_task_on_event(const std::type_info & info, core::Base * i,core::LocalTask* t) override {
        core::BaseDataContainer::add_task_on_event(info,i,t);
    }

    void del_task_on_event(const std::type_info & info, core::Base * i,core::LocalTask* t) override {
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

    const void * getValueVoid() const override {
        return (void*) m_data->getValueVoidPtr();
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

    void endEdit() override { m_data->endEditVoidPtr(); }

    void update() override {
        std::cout << "UPDATE IS CALLED in SofaDataLinkIn" << std::endl;
    }

    sofa::core::objectmodel::BaseData * getData() { return m_data; }

private:
    sofa::core::objectmodel::BaseData * m_data;
    core::InternalDataContainer m_internalData;
    unsigned m_nmodifs;
    core::helper::CanCast::UPtr m_caster;
    core::LocalTask m_task_update;
    AssistSofaDataWrapper::SPtr m_link_assist;
};


//class SofaDataLinkIn : public core::BaseDataLinkIn {
//public:

//    typedef std::shared_ptr<SofaDataLinkIn> SPtr;

//    SofaDataLinkIn(assist::core::TaskNode * node,const core::BaseLink::InitLink & init,sofa::core::objectmodel::BaseData * d)
//    : BaseDataLinkIn(init)
//    , m_data(d)
//    , m_internalData(this)
//    , m_assist_data(node,m_data->getValueTypeInfo(),"assist_sofa_data") {
//        init.m_owner->registerInputLink(this);
//    }

//    virtual ~SofaDataLinkIn() {
//        if (m_owner)
//            m_owner->unregisterInputLink(this);
//    }

//    core::BaseDataContainer * getLinked() const {
//        if (! m_data->parentData.isSet()) return NULL;

//        if (m_assist_data.getAssistData() != NULL)
//            return m_assist_data.getAssistData();

//        // An assist data is added as input of the parent data
//        // We search in the input of the connected data if we find an assist type
//        // If we ind it, it is the core::BaseDataContainer on which we have to draw a connection

//        //target is the pointer of the parent data
//        sofa::core::objectmodel::BaseData * target = m_data->parentData.getTarget();
//        for (auto it=target->getOutputs().cbegin();it!=target->getOutputs().cend();it++) {
//            if (core::BaseDataContainer * c = dynamic_cast<core::BaseDataContainer *>(*it)) {
//                return c;
//            }
//        }

//        return NULL;
//    }

//    void doDisconnect(core::BaseDataContainer * ) override {
//        m_data->parentData.unSet();
//        m_assist_data.disconnect();
//    }

//    bool isConnected() const {
//        return getLinked()!=NULL;//m_data->parentData.isSet();
//    }

////    bool hasData(const core::BaseDataContainer * d) override { return d==getLinked(); }

//    bool canConnect(const std::type_info & l) {
//        if (m_assist_data.canCast(l)) return true;

//        // last try with typeconf
//        return core::TypeConvFactory::hasInputOutput(l,*m_data->getValueTypeInfo()->type_info());
//    }

//    void doConnect(core::BaseDataContainer * l) override {
//        if (l==NULL) return;
////        if (! canConnect(l->getTypeInfo())) return;

//        if (SofaDataOut * sofa = dynamic_cast<SofaDataOut*>(l)) {
//            m_assist_data.disconnect();
//            m_data->setParent(sofa->getData());
//        } else if (m_assist_data.canCast(l->getTypeInfo())) {
//            m_assist_data.connect(l);
////            m_data->setParent(&m_assist_data);
//            m_data->parentData.setTarget(&m_assist_data);
//            m_data->addInput(&m_assist_data);
//        } else {
//            std::cerr << "ERROR : I direct cast an assist type to a sofa type !!! This may be breaking, use typeconv instead or directly a sofa type " << std::endl;
//            m_assist_data.connect(l);
////            m_data->setParent(&m_assist_data);
//            m_data->parentData.setTarget(&m_assist_data);
//            m_data->addInput(&m_assist_data);
//        }
//    }

//    const std::type_info& getTypeInfo() const {
//        return *m_data->getValueTypeInfo()->type_info();
//    }

//    core::InternalDataContainer & internalData() override { return m_internalData; }

//private:
//    sofa::core::objectmodel::BaseData * m_data;
//    core::InternalDataContainer m_internalData;
//    AssistSofaDataWrapper m_assist_data;
//};

}
