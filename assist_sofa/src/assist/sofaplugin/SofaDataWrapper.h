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

//    sofa::core::objectmodel::DataCallback m_call_back;

    SofaDataOut(core::TaskNode * c,sofa::core::objectmodel::BaseData * d)
    : core::BaseParameter(core::BaseParameter::BaseInitParams(d->getName(),d->getHelp(),c))
    , core::BaseDataLink(core::BaseLink::InitLink(d->getName(),d->getHelp(),c))
    , m_data(d)
    , m_internalData(this)
    , m_nmodifs(0)
    , m_caster(core::helper::CanCast::create(*d->getValueTypeInfo()->type_info())) {
        sofa::core::objectmodel::DDGNode::addInput(m_data);
        m_data->addOutput(this);
    }

    bool canConnect(const std::type_info & l) override {
        return m_caster->canCast(l);
    }

    BaseDataContainer * getLinked() const override {
        std::cout << "GET LINKED" << std::endl;
        if (! m_data->parentData.isSet()) return NULL;

        // A SofaDataOut is added as output of the parent data
        // We search in the input of the connected data if we find an assist type
        // If we ind it, it is the core::BaseDataContainer on which we have to draw a connection

        //target is the pointer of the parent data
        sofa::core::objectmodel::BaseData * target = m_data->parentData.getTarget();
        std::cout << "PARENT SET out:" << target->getOutputs().size() << std::endl;
        for (auto it=target->getOutputs().cbegin();it!=target->getOutputs().cend();it++) {
            std::cout << typeid(*it).name() << std::endl;

            if (SofaDataOut * c = dynamic_cast<SofaDataOut *>(*it)) {
                return c;
            }
        }

        return NULL;
    }

    bool isConnected() const override {
        std::cout << "IC CO = " << m_data->parentData.isSet() << std::endl;
        return m_data->parentData.isSet();
    }

    void doConnect(BaseDataContainer * l) override {
        if (l==NULL) return;

        std::cout << "SET PARENT " << l->getName() << " " << l->getTypeInfo().name() << std::endl;


        if (SofaDataOut * sofa = dynamic_cast<SofaDataOut*>(l)) {
//            m_assist_data.disconnect();
            std::cout << "CASRT OK " << std::endl;
            m_data->setParent(sofa->getData());
        }
    }

    void doDisconnect(BaseDataContainer * ) override {
        m_data->parentData.unSet();
    }

    const std::string & getHelp() const override {
        return m_data->getHelp();
    }

    virtual ~SofaDataOut() {
//        if (getOwner())
//            getOwner()->unregisterParam(this);

//        for (auto it=m_data->getInputs().cend();it!=m_data->getInputs().cend();it++) {
//            if ((*it)==this) m_data->delInput(this);
//        }
        sofa::core::objectmodel::DDGNode::delInput(m_data);
    }

    /// Notify links that the DGNode has been modified
    void notifyEndEdit() override {
//        std::cout << "DATA MOD" << std::endl;
        sofa::core::objectmodel::DDGNode::notifyEndEdit();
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

    void endEdit() override {
        m_data->endEditVoidPtr();
    }

    void update() override {
        std::cout << "UPDATE IS CALLED in SofaDataLinkIn" << std::endl;
    }

    sofa::core::objectmodel::BaseData * getData() { return m_data; }

private:
    sofa::core::objectmodel::BaseData * m_data;
    core::InternalDataContainer m_internalData;
    unsigned m_nmodifs;
    core::helper::CanCast::UPtr m_caster;
};

//class AssistSofaDataWrapper : public sofa::core::objectmodel::BaseData, public assist::core::DeleteListener {
//public:

//    class AssisSofaTaskInput : public assist::core::TaskInputs {
//    public:

//        typedef std::shared_ptr<AssisSofaTaskInput> SPtr;

//        virtual void install() {}

//        virtual void uninstall() {}

//        virtual void clearLinkFromTasks(assist::core::BaseLink* ) {}

////        virtual bool accept_event(core::TaskEvent * /*ev*/,const core::Base * /*t*/) { return true; }

//        static inline SPtr create() { return std::shared_ptr<AssisSofaTaskInput>(new AssisSofaTaskInput()); }
//    };


//    AssistSofaDataWrapper(assist::core::TaskNode * node, const sofa::defaulttype::AbstractTypeInfo* type,const std::string& helpMsg, DataFlags flags = FLAG_DEFAULT)
//    : sofa::core::objectmodel::BaseData(helpMsg,flags)
//    , m_assist_data(NULL)
//    , m_typeinfo(type)
//    , m_caster(core::helper::CanCast::create(*type->type_info()))
//    , m_node(node)
//    {
//        m_task_input = AssisSofaTaskInput::create();
//        m_task_callback = m_node->installTask("UpdateSofaData",[this](core::TaskEvent*){
//            this->setDirtyOutputs();
//            this->notifyEndEdit(); // notify sofa that the assist data has been modified
//        }).addInputs(m_task_input);


//    }

//    virtual ~AssistSofaDataWrapper() {
//        disconnect();
//    }

//    void notify_deleted(assist::core::BaseConnectable * ) override {
//        disconnect();
//    }

//    //these function should never be called
//    virtual bool read(const std::string& /*value*/) { return false; }

//    void printValue(std::ostream& os) const { os << getValueString(); }

//    virtual std::string getValueString() const {
//        if (m_assist_data==NULL) return "";
//        return m_assist_data->getValueString();
//    }

//    virtual std::string getDefaultValueString() const {
//        if (m_assist_data==NULL) return "";
//        return m_assist_data->getValueString();
//    }

//    virtual std::string getValueTypeString() const {
//        if (m_assist_data==NULL) return "";
//        return m_assist_data->getTypeInfo().name();
//    }

//    virtual const sofa::defaulttype::AbstractTypeInfo* getValueTypeInfo() const {
//        return m_typeinfo;
//    }

//    //these function should never be called
//    virtual bool doCopyValueFrom(const BaseData* /*parent*/) {
//        if (m_assist_data==NULL) return false;
//        return false;
//    }

//    //these function should never be called
//    virtual bool doSetValueFromLink(const BaseData* /*parent*/) {
//        if (m_assist_data==NULL) return false;
//        return false;
//    }

//    virtual bool doIsExactSameDataType(const BaseData* parent) {
//        if (m_assist_data==NULL) return false;
//        return canCast(*parent->getValueTypeInfo()->type_info());
//    }

//    virtual const void* doGetValueVoidPtr() const {
//        if (m_assist_data==NULL) return NULL;
//        return m_assist_data->getValueVoid();
//    }

//    virtual void* doBeginEditVoidPtr() {
//        if (m_assist_data==NULL) return NULL;
//        return m_assist_data->beginEditVoid();
//    }

//    virtual void doEndEditVoidPtr() {
//        if (m_assist_data==NULL) return;
//        return m_assist_data->endEdit();
//    }

//    inline void connect(core::BaseDataContainer * l) {
//        if (m_assist_data != NULL) disconnect();

//        m_assist_data = l;
//        m_assist_data->add_task_on_event(typeid(assist::core::TaskEvent_Modification),
//                                         m_node,
//                                         m_task_callback.get());

//        m_assist_data->addListner(this);
//    }

//    inline void disconnect() {
//        if (m_assist_data == NULL) return;

//        m_assist_data->del_task_on_event(typeid(assist::core::TaskEvent_Modification),
//                                         m_node,
//                                         m_task_callback.get());

//        m_assist_data->delListner(this);

//        m_assist_data = NULL;
//    }

//    bool canCast(const std::type_info & l) {
//        return m_caster->canCast(l);
//    }

//    core::BaseDataContainer * getAssistData() const { return m_assist_data; }

//private:
//    core::BaseDataContainer * m_assist_data;
//    const sofa::defaulttype::AbstractTypeInfo* m_typeinfo;
//    core::helper::CanCast::UPtr m_caster;
//    assist::core::TaskNode * m_node;
//    assist::core::LocalTask::SPtr m_task_callback;
//    AssisSofaTaskInput::SPtr m_task_input;
//};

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
