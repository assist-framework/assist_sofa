#pragma once

#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/objectmodel/BaseContext.h>
#include <sofa/core/objectmodel/Context.h>

#include <sofa/defaulttype/typeinfo/NameOnlyTypeInfo.h>
#include <assist/core/model/TaskEvent.h>
#include <assist/core/model/TaskPolicy.h>
#include <assist/core/factory/TypeConvFactory.h>
#include <assist/sofaplugin/AssistSofaTypes.h>
#include <assist/sofaplugin/AssistSofaConvFactory.h>

namespace assist::sofaplugin {


class SofaParamsWrapper : public virtual core::BaseDataContainer, public virtual core::BaseLink, public virtual core::TaskContainer, public core::DeleteListener, public sofa::core::objectmodel::DDGNode {
public:

    typedef std::shared_ptr<SofaParamsWrapper> SPtr;
    typedef std::weak_ptr<SofaParamsWrapper> WPtr;

    class BaseAssistSofaInput : public assist::core::DeleteListener {
    public:
        typedef std::shared_ptr<BaseAssistSofaInput> SPtr;

        BaseAssistSofaInput(SofaParamsWrapper * owner,core::BaseDataContainer * d)
        : m_owner(owner)
        , m_input(d) {
            m_input->addListner(this);
            m_input->add_task_on_event(typeid(core::TaskEvent_Modification),m_owner,&m_owner->m_task_update);
        }

        virtual ~BaseAssistSofaInput() {
            m_input->delListner(this);
            m_input->del_task_on_event(typeid(core::TaskEvent_Modification),m_owner,&m_owner->m_task_update);
        }

        void notify_deleted(BaseConnectable *) override {
            m_owner->delInput();
        }

        core::BaseDataContainer * getAssistData() { return m_input; }

        virtual void update() = 0;

    protected:
        SofaParamsWrapper * m_owner;
        core::BaseDataContainer * m_input;
        core::TypeConvFactory::TypeConvEntry::SPtr m_entry;
    };

    class AssistSofaInputTypeConvWrapper : public BaseAssistSofaInput {
    public:

        typedef std::shared_ptr<AssistSofaInputTypeConvWrapper> SPtr;

        AssistSofaInputTypeConvWrapper(SofaParamsWrapper * owner,core::BaseDataContainer * d)
        : BaseAssistSofaInput(owner,d) {
            m_entry = core::TypeConvFactory::getEntry(m_input->getTypeInfo(),
                                                      m_owner->getTypeInfo());
        }
        void update() override {
            m_entry->conv(m_input->getTypeInfo(),m_input->getValueVoid(),
                          m_owner->getTypeInfo(),m_owner->beginEditVoid());
            m_owner->endEdit();
        }
    private:
        core::TypeConvFactory::TypeConvEntry::SPtr m_entry;
    };

    class AssistSofaInputCopyWrapper : public BaseAssistSofaInput {
    public:

        typedef std::shared_ptr<AssistSofaInputCopyWrapper> SPtr;

        AssistSofaInputCopyWrapper(SofaParamsWrapper * owner,core::BaseDataContainer * d)
        : BaseAssistSofaInput(owner,d) {}

        void update() {
            m_input->copyVoidValueToData(m_owner);
        }
    };

    SofaParamsWrapper(sofa::core::objectmodel::BaseData * d)
    : core::BaseLink(core::BaseInitLink(d->getName(),d->getHelp(),NULL))
    , m_sofa_data(d)
    , m_internalData(this)
    , m_nmodifs(0)
    , m_task_update(this,"update_sofa_data",[this](core::TaskEvent*) { update_from_assist(); })
    , m_link_in_assist(NULL)
    , m_force_cast(NULL)
    {
        m_sofa_data->addOutput(this);
        addFlag(NO_SAVE);
    }

//     const std::string getPath() const override {
//         return BaseConnectable::linkStr() + m_sofa_data->getOwner()->toBaseObject()->getContext()->getName() + "." +
// //               m_sofa_data->getOwner()->getPathName() + "." + m_sofa_data->getName();
//                 m_sofa_data->getLinkPath();
//     }

    virtual ~SofaParamsWrapper() {
        notify_delete_to_listeners();
    }

    void doDelOutput(DDGNode* n) override {
        sofa::core::objectmodel::DDGNode::doDelOutput(n);
        m_link_in_assist= NULL;
        delInput();
        delOutput(NULL);
    }

    //if its exactly the same type we will create a wrapper in sofa to link the data
    //else we will use typeconv
    bool canAddInput(BaseConnectable * c) override {
        auto l = dynamic_cast<core::BaseDataContainer*>(c);
        if (l == NULL) return false;
        return l->getTypeInfo() == getTypeInfo() ||
               core::TypeConvFactory::hasInputOutput(l->getTypeInfo(),*m_sofa_data->getValueTypeInfo()->type_info());
    }

    //
    bool canAddOutput(BaseConnectable * c) override {
        auto l = dynamic_cast<core::BaseDataContainer*>(c);
        if (l == NULL) return false;
//        if (dynamic_cast<SofaParamsWrapper *>(l)) return false; //in this case thats the input (l) that will accept the connection
//        return l->getTypeInfo() == getTypeInfo() ||
//               core::TypeConvFactory::hasInputOutput(l->getTypeInfo(),*m_sofa_data->getValueTypeInfo()->type_info());

        return AssistSofaConvFactory::canCast(l->getTypeInfo(),getTypeInfo());
    }

    void update_from_assist() {
        if (m_link_in_assist)
            m_link_in_assist->update();
    }

    BaseDataContainer * getInLinked() const {
        //If the shared pointer is not NULL that means that we are connected to an assist data
        //in practice the sofa data has a parent vut it's just a AssistSofaDataWrapper
        //that redirect calls to assist
        if (m_link_in_assist) {
            return m_link_in_assist->getAssistData();
        }

        // A SofaParamsWrapper is added as output of the parent data
        // We search in the input of the connected data if we find an assist type
        // If we find it, it is the core::BaseDataContainer on which we have to draw a connection

        if (! m_sofa_data->parentData.isSet()) return NULL;
        //target is the pointer of the parent data
        sofa::core::objectmodel::BaseData * target = m_sofa_data->parentData.getTarget();
        if (target == NULL) return NULL;

        for (auto it=target->getOutputs().cbegin();it!=target->getOutputs().cend();it++) {
            if (SofaParamsWrapper * c = dynamic_cast<SofaParamsWrapper *>(*it))
                return c;
        }

        return NULL;
    }

    void addOutput(BaseConnectable * c) override {
        auto l = dynamic_cast<core::BaseDataContainer*>(c);
        if (l == NULL) return;

        if (core::TypeConvFactory::hasInputOutput(l->getTypeInfo(),*m_sofa_data->getValueTypeInfo()->type_info())) {
            m_force_cast=&l->getTypeInfo();
            l->addInput(this);
            m_force_cast=NULL;
            // c->addListner(this);
        }
    }

    void addInput(BaseConnectable * c) override {
        auto l = dynamic_cast<core::BaseDataContainer*>(c);
        if (l == NULL) return;

        if (SofaParamsWrapper * sofa = dynamic_cast<SofaParamsWrapper*>(l)) {
            delInput();
            m_sofa_data->setParent(sofa->getData());
        } else if (l->getTypeInfo() == *m_sofa_data->getValueTypeInfo()->type_info()) {
            delInput();
            m_link_in_assist = BaseAssistSofaInput::SPtr(new AssistSofaInputCopyWrapper(this,l));
            m_link_in_assist->update();
        } else if (core::TypeConvFactory::hasInputOutput(l->getTypeInfo(),*m_sofa_data->getValueTypeInfo()->type_info())) {
            delInput();
            m_link_in_assist = BaseAssistSofaInput::SPtr(new AssistSofaInputTypeConvWrapper(this,l));
            m_link_in_assist->update();
        }
    }

    void delInput(BaseConnectable * = NULL) override {
        m_sofa_data->parentData.unSet();
        if (m_link_in_assist) m_link_in_assist = NULL;
    }

    //nothing to do sofa do not see output on assist
    void delOutput(BaseConnectable * c) override {
        // c->delListner(this);
    }

    void getInputs(std::vector<BaseConnectable *> & c) const override {
        BaseConnectable * linked = getInLinked();
        if (linked) c.push_back(linked);
    }

    //nothing to do sofa do not see output on assist
    void getOutputs(std::vector<BaseConnectable *> & ) const override {}

    bool hasInput() const override { return getInLinked(); }

    //nothing to do sofa do not see output on assist
    bool hasOutput() const override { return false; }

    void notify_deleted(BaseConnectable * l) override {
        BaseDataContainer * data = dynamic_cast<BaseDataContainer * >(l);
        if (data == NULL) return;

        if (data == getInLinked()) delInput(data);
    }

    bool isValid() const override { return true; }

    const std::string & getHelp() const override {
        return m_sofa_data->getHelp();
    }

    /// Notify links that the DGNode has been modified
    void notifyEndEdit() override {
//        m_sofa_data->updateIfDirty();//setDirtyValue();
        m_nmodifs++;
        signal_modification.notify_event(this);
    }

    void add_task_on_event(const std::type_info & info, core::BaseConnectable * i,core::LocalTask* t) override {
        core::BaseDataContainer::add_task_on_event(info,i,t);
    }

    void del_task_on_event(const std::type_info & info, core::BaseConnectable * i,core::LocalTask* t) override {
        core::BaseDataContainer::del_task_on_event(info,i,t);
    }

    const std::string & getName() const override {
        return m_sofa_data->getName();
    }

    std::string getValueString() const override {
        return m_sofa_data->getValueString();
    }

    void setValueString(const char * str) override {
        m_sofa_data->read(str);
    }

    const void * getValueVoid() const override {
        return (const void*) m_sofa_data->getValueVoidPtr();
    }

    void * beginEditVoid() override {
        return m_sofa_data->beginEditVoidPtr();
    }

    long getNbModification() const override {
        return m_nmodifs;
    }

    void copyVoidValueFromData(BaseParams * data) override {
        if (dynamic_cast<SofaParamsWrapper*>(data)) {
            std::cerr << "You are trying to copy data(void) in assist to a sofa data. This should be handeled by sofa !" << std::endl;
            return; //this should be handeled by sofa
        }

        std::cout << "copyVoidValueFromData" << std::endl;
        data->copyVoidValueToData(this);
    }

    void copyVoidValueToData(BaseParams * data) const override {
        if (dynamic_cast<SofaParamsWrapper*>(data)) {
            std::cerr << "You are trying to copy data(void) in assist to a sofa data. This should be handeled by sofa !" << std::endl;
            return; //this should be handeled by sofa
        }

        std::cout << "copyVoidValueToData" << std::endl;
        data->copyVoidValueFromData((BaseDataContainer *) this);
    }

    core::InternalDataContainer & internalData() override { return m_internalData; }

    const std::type_info& getTypeInfo() const {
        if (m_force_cast) return *m_force_cast;
        return *m_sofa_data->getValueTypeInfo()->type_info();
    }

    void endEdit() override { m_sofa_data->endEditVoidPtr(); }

    void update() override {
        std::cerr << "UPDATE IS CALLED in SofaDataLinkIn " << std::endl;
    }

    sofa::core::objectmodel::BaseData * getData() { return m_sofa_data; }

    std::string getDefaultValueString() const override { return m_sofa_data->getDefaultValueString(); }

    BaseAssistSofaInput::SPtr getLinkIn() { return m_link_in_assist; }

private:
    sofa::core::objectmodel::BaseData * m_sofa_data;
    core::InternalDataContainer m_internalData;
    unsigned m_nmodifs;
    core::LocalTask m_task_update;
    BaseAssistSofaInput::SPtr m_link_in_assist;
    const std::type_info * m_force_cast;
};





//class SofaLinkWrapper : public core::BaseDataLinkIn {
//public:

//    typedef std::shared_ptr<SofaLinkWrapper> SPtr;

//    SofaLinkWrapper(core::TaskNode * c,sofa::core::objectmodel::BaseLink * d)
//    : core::BaseDataLinkIn(core::BaseLink::InitLink(d->getName(),d->getHelp(),c))
//    , m_sofa_link(d)
//    , m_internalData(this) {
//        addFlag(NO_SAVE);
//    }

//    virtual ~SofaLinkWrapper() {}

//    const std::string & getHelp() const override {
//        return m_sofa_link->getHelp();
//    }

////    void add_task_on_event(const std::type_info & info, core::Base * i,core::LocalTask* t) override {
////        core::BaseDataContainer::add_task_on_event(info,i,t);
////    }

////    void del_task_on_event(const std::type_info & info, core::Base * i,core::LocalTask* t) override {
////        core::BaseDataContainer::del_task_on_event(info,i,t);
////    }

//    const std::string & getName() const override {
//        return m_sofa_link->getName();
//    }

////    std::string getValueString() const override {
////        return m_sofa_link->getValueString();
////    }

////    void setValueString(const char * str) override { m_local_string = str;}

////    const void * getValueVoid() const override { return &m_local_string; }

////    void * beginEditVoid() override { return &m_local_string; }

////    long getNbModification() const override { return 0; }

//    core::InternalDataContainer & internalData() override { return m_internalData; }

//    const std::type_info& getTypeInfo() const {
//        return typeid(SofaLinkWrapper);
//    }

////    void endEdit() override {}

//    sofa::core::objectmodel::BaseLink * getLink() { return m_sofa_link; }

//    bool canAddInput(BaseConnectable * ) override { return false;}

//    bool canAddOutput(BaseConnectable * ) override { return false;}

//    void getInputs(std::vector<BaseConnectable *> & ) const override {}

//    void getOutputs(std::vector<BaseConnectable *> & ) const override {}

//    bool hasInput() const override { return false; }

//    bool hasOutput() const override { return false; }

//    void addInput(BaseConnectable * ) override {}

//    void addOutput(BaseConnectable * ) override {}

//    void delInput(BaseConnectable * ) override {}

//    void delOutput(BaseConnectable * ) override {}

////    void copyVoidValueFromData(core::BaseDataContainer * ) override {}

////    void copyVoidValueToData(core::BaseDataContainer * ) const override {}

//    void addDataOutput(core::BaseDataContainer * ) override {}

//    void addDataInput(core::BaseDataContainer * ) override {}

//    void delDataOutput(core::BaseDataContainer * ) override {}

//    void delDataInput(core::BaseDataContainer * ) override {}

//    void getDataInputs(std::vector<core::BaseDataContainer *> &) const override {}

//    void getDataOutputs(std::vector<core::BaseDataContainer *> &) const override {}

//    core::BaseDataContainer * getLinked() const override { return NULL; }

//private:
//    sofa::core::objectmodel::BaseLink * m_sofa_link;
//    core::InternalDataContainer m_internalData;
//    std::string m_local_string;
//};

}
