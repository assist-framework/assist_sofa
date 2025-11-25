#pragma once

#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/objectmodel/BaseContext.h>
#include <sofa/core/objectmodel/Context.h>

#include <sofa/defaulttype/typeinfo/NameOnlyTypeInfo.h>
#include <assist/core/model/tasks/TaskInputs.h>
#include <assist/core/model/tasks/TaskRequirements.h>
#include <assist/core/factory/TypeConvFactory.h>
#include <assist/sofaplugin/AssistSofaConvFactory.h>

namespace assist::sofaplugin {

class SofaParamsWrapper : public virtual core::BaseDataSignal, public virtual core::BaseLink, public sofa::core::objectmodel::DDGNode {
public:

    typedef std::shared_ptr<SofaParamsWrapper> SPtr;

    class BaseAssistSofaInput {
    public:
        typedef std::shared_ptr<BaseAssistSofaInput> SPtr;

        BaseAssistSofaInput(SofaParamsWrapper * owner,core::BaseDataSignal * d)
        : m_owner(owner)
        , m_input(d) {

            m_trampoline = core::make_trampoline<&BaseAssistSofaInput::do_update>();

            m_input->allocator()->add_delete_callback(this,[this,d]() { m_owner->delInput(d); });
            m_input->signal_modification.add_input_on_event(NULL,m_trampoline,this);
        }

        virtual ~BaseAssistSofaInput() {
            m_input->allocator()->del_delete_callback(this);
            m_input->signal_modification.del_input_on_event(m_trampoline);
        }

        core::BaseDataSignal * getAssistData() { return m_input; }

        virtual void update() = 0;

        core::Allocator * allocator() { return m_input->allocator(); }

    protected:
        void do_update(core::TaskEvent_Modification *) {
            update();
        }

        SofaParamsWrapper * m_owner;
        core::BaseDataSignal * m_input;
        core::TypeConvFactory::TypeConvEntry::SPtr m_entry;
        core::Trampoline<core::TaskEvent_Modification> m_trampoline;

    };

    class AssistSofaInputTypeConvWrapper : public BaseAssistSofaInput {
    public:

        typedef std::shared_ptr<AssistSofaInputTypeConvWrapper> SPtr;

        AssistSofaInputTypeConvWrapper(SofaParamsWrapper * owner,core::BaseDataSignal * d)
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

        AssistSofaInputCopyWrapper(SofaParamsWrapper * owner,core::BaseDataSignal * d)
            : BaseAssistSofaInput(owner,d) {}

        void update() {
            m_input->copyVoidValueToData(m_owner);
        }
    };

    SofaParamsWrapper(sofa::core::objectmodel::BaseData * d)
        : core::BaseLink(assist::core::BaseInitLink(d->getName().c_str(),d->getHelp().c_str(),NULL))
        , m_sofa_data(d)
        , m_internalData(this)
        , m_nmodifs(0)
        , m_link_in_assist(NULL)
        , m_force_cast(NULL)
    {
        m_sofa_data->addOutput(this);
        addFlag(NO_SAVE);
    }

    virtual ~SofaParamsWrapper() {
        std::cout << "DELETE WRAPPER" << std::endl;
        delInput();
        delOutput(NULL);
    }

    const std::string getOwnerPath() const override {
        return m_sofa_data->getOwner()->toBaseObject()->getContext()->getRootContext()->getName() + "." + m_sofa_data->getOwner()->getPathName();
    }

    virtual BaseDataSignal * getLinked() override { return NULL; }

    bool canConnect(BaseDataSignal * incoming) const override {
        if (! BaseDataSignal::canConnect(incoming)) return false;
        return false;
    }

    void connect(BaseDataSignal * ) override {}

    void disconnect(BaseDataSignal * ) override {}


    bool isConnected() const override {
        return true;
    }

    bool isValid() override { return true; } //m_link_in_assist!=NULL ? m_link_in_assist->isValid() : false; }

    bool isLocalValid() const { return true; }

    bool isConnected(BaseDataSignal * l) const { return false; }

    void doDelInput(DDGNode* n) override {
        sofa::core::objectmodel::DDGNode::doDelInput(n);
        delete this;
    }

    void doDelOutput(DDGNode* n) override {
        sofa::core::objectmodel::DDGNode::doDelOutput(n);
        // m_link_in_assist= NULL;
        delInput();
        delOutput(NULL);
    }

    //if its exactly the same type we will create a wrapper in sofa to link the data
    //else we will use typeconv
    bool canAddInput(BaseConnectable * c) {
        auto l = dynamic_cast<core::BaseDataSignal*>(c);
        if (l == NULL) return false;
        return l->getTypeInfo() == getTypeInfo() ||
                core::TypeConvFactory::hasInputOutput(l->getTypeInfo(),*m_sofa_data->getValueTypeInfo()->type_info());
    }

    //
    bool canAddOutput(BaseConnectable * c) {
        auto l = dynamic_cast<core::BaseDataSignal*>(c);
        if (l == NULL) return false;
        //        if (dynamic_cast<SofaParamsWrapper *>(l)) return false; //in this case thats the input (l) that will accept the connection
        //        return l->getTypeInfo() == getTypeInfo() ||
        //               core::TypeConvFactory::hasInputOutput(l->getTypeInfo(),*m_sofa_data->getValueTypeInfo()->type_info());

        return AssistSofaConvFactory::canCast(l->getTypeInfo(),getTypeInfo());
    }

    void update_from_assist(core::TaskEvent*) {
        if (m_link_in_assist)
            m_link_in_assist->update();
    }

    BaseDataSignal * getInLinked() const {
        //If the shared pointer is not NULL that means that we are connected to an assist data
        //in practice the sofa data has a parent vut it's just a AssistSofaDataWrapper
        //that redirect calls to assist
        if (m_link_in_assist) {
            return m_link_in_assist->getAssistData();
        }

        // A SofaParamsWrapper is added as output of the parent data
        // We search in the input of the connected data if we find an assist type
        // If we find it, it is the core::BaseDataSignal on which we have to draw a connection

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

    void addOutput(BaseConnectable * c) {
        std::cout << "ADD OUTPUT" << std::endl;
        auto l = dynamic_cast<core::BaseDataSignal*>(c);
        if (l == NULL) return;

        if (AssistSofaConvFactory::canCast(l->getTypeInfo(),getTypeInfo())) {
            m_force_cast=&l->getTypeInfo();

            l->allocator()->add_delete_callback(this,[this,l]{delOutput(l);});

            m_force_cast=NULL;
        }
    }

    void addInput(BaseConnectable * c) {
        std::cout << "ADD INPUT" << std::endl;
        auto l = dynamic_cast<core::BaseDataSignal*>(c);
        if (l == NULL) return;

        if (SofaParamsWrapper * sofa = dynamic_cast<SofaParamsWrapper*>(l)) {
            delInput();
            m_sofa_data->setParent(sofa->getData());
        } else if (l->getTypeInfo() == *m_sofa_data->getValueTypeInfo()->type_info()) {
            delInput();
            m_link_in_assist = BaseAssistSofaInput::SPtr(new AssistSofaInputCopyWrapper(this,l));
            m_link_in_assist->update();

            m_link_in_assist->allocator()->add_delete_callback(this,[this]() { delInput(); });
        } else if (core::TypeConvFactory::hasInputOutput(l->getTypeInfo(),*m_sofa_data->getValueTypeInfo()->type_info())) {
            delInput();
            m_link_in_assist = BaseAssistSofaInput::SPtr(new AssistSofaInputTypeConvWrapper(this,l));
            m_link_in_assist->update();

            m_link_in_assist->allocator()->add_delete_callback(this,[this]() { delInput(); });
        }
    }

    inline void delInput() {
        if (m_link_in_assist==NULL) return;
        delInput(dynamic_cast<BaseConnectable*>(m_link_in_assist.get()));
    }

    void delInput(BaseConnectable * c) {
        auto l = dynamic_cast<BaseAssistSofaInput*>(c);
        if (l==NULL) return;

        if (m_link_in_assist.get() == l) {
            m_sofa_data->parentData.unSet();
            m_link_in_assist->allocator()->del_delete_callback(this);
            m_link_in_assist = NULL;
        }
    }

    //nothing to do sofa do not see output on assist
    void delOutput(BaseConnectable * l) {
        if (l!=NULL)
            l->allocator()->del_delete_callback(this);
    }

    const char * getHelp() const override {
        return m_sofa_data->getHelp().c_str();
    }

    /// Notify links that the DGNode has been modified
    void notifyEndEdit() override {
        //        m_sofa_data->updateIfDirty();//setDirtyValue();
        m_nmodifs++;
        signal_modification.notify_event(this);
    }

//    void add_input_on_event(const std::type_info & type,core::BaseLocalTask* t) override {
//        core::BaseDataSignal::add_input_on_event(type,t);
//    }

//    void del_input_on_event(const std::type_info & type,core::BaseLocalTask* t) override {
//        core::BaseDataSignal::del_input_on_event(type,t);
//    }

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

    void copyVoidValueFromData(BaseData * data) override {
        if (dynamic_cast<SofaParamsWrapper*>(data)) {
            std::cerr << "You are trying to copy data(void) in assist to a sofa data. This should be handeled by sofa !" << std::endl;
            return; //this should be handeled by sofa
        }

        std::cout << "copyVoidValueFromData" << std::endl;
        data->copyVoidValueToData(this);
    }

    void copyVoidValueToData(BaseData * data) const override {
        if (dynamic_cast<SofaParamsWrapper*>(data)) {
            std::cerr << "You are trying to copy data(void) in assist to a sofa data. This should be handeled by sofa !" << std::endl;
            return; //this should be handeled by sofa
        }

        std::cout << "copyVoidValueToData" << std::endl;
        data->copyVoidValueFromData((BaseDataSignal *) this);
    }

    core::InternalDataContainer & internalData() override { return m_internalData; }

    const std::type_info& getTypeInfo() const override {
        if (m_force_cast) return *m_force_cast;
        return *m_sofa_data->getValueTypeInfo()->type_info();
    }

    void endEdit() override {
        m_sofa_data->endEditVoidPtr();
    }

    void update() override {
        std::cerr << "UPDATE IS CALLED in SofaDataLinkIn " << std::endl;
    }

    sofa::core::objectmodel::BaseData * getData() { return m_sofa_data; }

    std::string getDefaultValueString() const override { return m_sofa_data->getDefaultValueString(); }

    BaseAssistSofaInput::SPtr getLinkIn() { return m_link_in_assist; }

    bool updateDataValid() override { return true; }

    core::Allocator * allocator() override { return &m_deallocator; }

private:
    sofa::core::objectmodel::BaseData * m_sofa_data;
    core::InternalDataContainer m_internalData;
    unsigned m_nmodifs;
    BaseAssistSofaInput::SPtr m_link_in_assist;
    const std::type_info * m_force_cast;

    core::Allocator m_deallocator; //must be define at the end of the child class so that it will be called first during the delete
};


static inline SofaParamsWrapper * toAssist(sofa::core::objectmodel::BaseData * data) {
    for (auto it=data->getOutputs().cbegin();it!=data->getOutputs().cend();it++) {
        if (auto res = dynamic_cast<SofaParamsWrapper*>(*it)) {
            return res;
        }
    }

    SofaParamsWrapper * assist_id = new SofaParamsWrapper(data);
    return assist_id;
}

}
