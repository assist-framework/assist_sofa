#pragma once

#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/objectmodel/BaseContext.h>
#include <sofa/core/objectmodel/Context.h>

#include <sofa/defaulttype/typeinfo/NameOnlyTypeInfo.h>
#include <assist/core/model/TaskEvent.h>
#include <assist/core/model/TaskPolicy.h>
#include <assist/core/factory/TypeConvFactory.h>
#include <assist/sofaplugin/AssistSofaConvFactory.h>

namespace assist::sofaplugin {

class SofaParamsWrapper : public virtual core::BaseDataContainer, public virtual core::BaseLink, public virtual core::TaskContainer, public sofa::core::objectmodel::DDGNode {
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

        void notify_deleted(DeleteNotifyer * c) override {
            auto i = dynamic_cast<core::BaseDataContainer *>(c);
            if (i==m_input) m_owner->delInput(i);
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
    : core::BaseLink(core::BaseInitLink(d->getName().c_str(),d->getHelp().c_str(),NULL))
    , m_allocator(core::BaseAllocator::create([](){

                                                }, // creation
                                                  [this](){
                                                      std::cout << "CALLING DESTRUCTOR" << std::endl;
                                                      notify_delete_to_listeners(); clear_input_output();
                                                  })) // delete
    , m_sofa_data(d)
    , m_internalData(this)
    , m_nmodifs(0)
    , m_task_update(this,"update_sofa_data","Update task from sofa data to assist",[this](core::TaskEvent*) { update_from_assist(); })
    , m_link_in_assist(NULL)
    , m_force_cast(NULL)
    {
        m_sofa_data->addOutput(this);
        addFlag(NO_SAVE);
        // m_shared = std::shared_ptr<SofaParamsWrapper>(this,[](SofaParamsWrapper*){});
        m_shared = SPtr(this);
    }

    virtual ~SofaParamsWrapper() {
         std::cout << "DESTROY ME" << std::endl;
    }

     const std::string getOwnerPath() const override {
         return m_sofa_data->getOwner()->toBaseObject()->getContext()->getRootContext()->getName() + "." + m_sofa_data->getOwner()->getPathName();
     }

     void doDelInput(DDGNode* n) override {
         std::cout << "DELINPUT" << std::endl;
         sofa::core::objectmodel::DDGNode::doDelInput(n);
         m_shared = NULL;
     }


    void doDelOutput(DDGNode* n) override {
        std::cout << "DELOUTPUT" << std::endl;
        sofa::core::objectmodel::DDGNode::doDelOutput(n);
        // m_link_in_assist= NULL;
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

        if (AssistSofaConvFactory::canCast(l->getTypeInfo(),getTypeInfo())) {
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

        c->addOutput(this);
        BaseConnectable::doAddInput(c);
    }

    inline void delInput() {
        if (m_link_in_assist==NULL) return;
        delInput(dynamic_cast<BaseConnectable*>(m_link_in_assist.get()));
    }

    void delInput(BaseConnectable * c) override {
        auto l = dynamic_cast<BaseAssistSofaInput*>(c);
        if (l==NULL) return;

        if (m_link_in_assist.get() == l) {
            m_sofa_data->parentData.unSet();
            m_link_in_assist = NULL;
            c->delOutput(this);
            BaseConnectable::doDelInput(c);
        }
    }

    //nothing to do sofa do not see output on assist
    void delOutput(BaseConnectable * ) override {
        // c->delListner(this);
    }

    bool hasInput() const override { return getInLinked(); }

    //nothing to do sofa do not see output on assist
    bool hasOutput() const override { return false; }

    bool isValid() const override { return true; }

    const char * getHelp() const override {
        return m_sofa_data->getHelp().c_str();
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

    const char * getName() const override {
        return m_sofa_data->getName().c_str();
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

    const std::type_info& getTypeInfo() const override {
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

    SPtr getShared() { return m_shared; }

private:
    core::BaseAllocator::UPtr m_allocator;
    sofa::core::objectmodel::BaseData * m_sofa_data;
    core::InternalDataContainer m_internalData;
    unsigned m_nmodifs;
    core::LocalTask m_task_update;
    BaseAssistSofaInput::SPtr m_link_in_assist;
    const std::type_info * m_force_cast;
    SPtr m_shared;

    const core::BaseAllocator::UPtr & getAllocator() const override { return m_allocator; }
};


static inline SofaParamsWrapper::SPtr toAssist(sofa::core::objectmodel::BaseData * data) {
    for (auto it=data->getOutputs().cbegin();it!=data->getOutputs().cend();it++) {
        if (auto res = dynamic_cast<SofaParamsWrapper*>(*it)) {
            return res->getShared();
        }
    }

    SofaParamsWrapper * assist_id = new SofaParamsWrapper(data);
    return assist_id->getShared();
}

}
