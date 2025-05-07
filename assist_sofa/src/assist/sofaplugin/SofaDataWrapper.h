#pragma once

#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/objectmodel/BaseContext.h>
#include <sofa/core/objectmodel/Context.h>

#include <sofa/defaulttype/typeinfo/NameOnlyTypeInfo.h>
#include <assist/core/model/TaskEvent.h>
#include <assist/core/model/TaskPolicy.h>
#include <assist/core/factory/TypeConvFactory.h>
#include <assist/sofaplugin/AssistSofaTypes.h>

namespace assist::sofaplugin {

class SofaParamsWrapper : public virtual core::BaseDataContainer, public virtual core::BaseLink, public core::LocalTask::TaskContainer, public core::DeleteListener, public sofa::core::objectmodel::DDGNode {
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

        void notify_deleted(ConnectableDeleteNotifier *) override {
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

    class BaseAssistSofaOutput : public assist::core::DeleteListener {
    public:

        typedef std::shared_ptr<BaseAssistSofaOutput> SPtr;

        BaseAssistSofaOutput(SofaParamsWrapper * owner,core::BaseDataContainer * d)
        : m_owner(owner)
        , m_output(d) {
            m_output->addListner(this);
        }

        virtual ~BaseAssistSofaOutput() {
            m_output->delListner(this);
        }

        core::BaseDataContainer * getAssistData() { return m_output; }

        void notify_deleted(ConnectableDeleteNotifier *) override {
            m_owner->delInput();
        }

        virtual void update() = 0;

    protected:
        SofaParamsWrapper * m_owner;
        core::BaseDataContainer * m_output;
    };

    class AssistSofaOutputTypeConvWrapper : public BaseAssistSofaOutput {
    public:

        AssistSofaOutputTypeConvWrapper(SofaParamsWrapper * owner,core::BaseDataContainer * d)
        : BaseAssistSofaOutput(owner,d) {
            m_entry = core::TypeConvFactory::getEntry(m_owner->getTypeInfo(),
                                                      m_output->getTypeInfo());
        }

        void update() override {
            m_entry->conv(m_owner->getTypeInfo(),m_owner->getValueVoid(),
                          m_output->getTypeInfo(),m_output->beginEditVoid());
            m_output->endEdit();
        }

    private:
        core::TypeConvFactory::TypeConvEntry::SPtr m_entry;
    };

    class AssistSofaOutputCopyWrapper : public BaseAssistSofaOutput {
    public:

        AssistSofaOutputCopyWrapper(SofaParamsWrapper * owner,core::BaseDataContainer * d)
        : BaseAssistSofaOutput(owner,d) {}

        void update() override {
            m_output->copyVoidValueFromData(m_owner);
        }
    };

    SofaParamsWrapper(sofa::core::objectmodel::BaseData * d)
    : core::BaseLink(core::BaseInitLink(d->getName(),d->getHelp(),NULL))
    , m_sofa_data(d)
    , m_internalData(this)
    , m_nmodifs(0)
    , m_task_update(this,"update_sofa_data",[this](core::TaskEvent*) {
            update_from_assist();
        })
    , m_link_in_assist(NULL)
    {
        m_sofa_data->addOutput(this);
        addFlag(NO_SAVE);
    }

    const std::string getPath() const override {
        return BaseConnectable::linkStr() + m_sofa_data->getOwner()->toBaseObject()->getContext()->getName() + "." +
//               m_sofa_data->getOwner()->getPathName() + "." + m_sofa_data->getName();
                m_sofa_data->getLinkPath();
    }

    virtual ~SofaParamsWrapper() {
//        m_sofa_data->delOutput(this);
    }

    void doDelOutput(DDGNode* n) override {
        sofa::core::objectmodel::DDGNode::doDelOutput(n);
        m_link_in_assist= NULL;
        delInput();
        delOutput();
    }

    //if its exactly the same type we will create a wrapper in sofa to link the data
    //else we will use typeconv
    bool canAddInput(BaseConnectable * c) override {
        auto l = dynamic_cast<core::BaseDataContainer*>(c);
        if (l == NULL) return false;
        return l->getTypeInfo() == getTypeInfo() ||
               core::TypeConvFactory::hasInputOutput(l->getTypeInfo(),*m_sofa_data->getValueTypeInfo()->type_info());;
    }

    //
    bool canAddOutput(BaseConnectable * c) override {
        auto l = dynamic_cast<core::BaseDataContainer*>(c);
        if (l == NULL) return false;
        if (dynamic_cast<SofaParamsWrapper *>(l)) return false; //in this case thats the input (l) that will accept the connection
        return l->getTypeInfo() == getTypeInfo() ||
               core::TypeConvFactory::hasInputOutput(l->getTypeInfo(),*m_sofa_data->getValueTypeInfo()->type_info());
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
        if (!canAddOutput(c)) return;

        if (l->getTypeInfo() == *m_sofa_data->getValueTypeInfo()->type_info()) {
            m_link_out_assist[l] = BaseAssistSofaOutput::SPtr(new AssistSofaOutputCopyWrapper(this,l));
            m_link_out_assist[l]->update();
        } else {
            m_link_out_assist[l] = BaseAssistSofaOutput::SPtr(new AssistSofaOutputTypeConvWrapper(this,l));
            m_link_out_assist[l]->update();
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

    void delOutput(BaseConnectable * l = NULL) override {
        m_link_out_assist.erase(l);
    }

    void getInputs(std::vector<BaseConnectable *> & c) const override {
        BaseConnectable * linked = getInLinked();
        if (linked) c.push_back(linked);
    }

    void getOutputs(std::vector<BaseConnectable *> & c) const override {
        for (auto it=m_link_out_assist.cbegin();it!=m_link_out_assist.cend();it++) {
            c.push_back(it->first);
        }
    }

    bool hasInput() const override { return getInLinked(); }

    bool hasOutput() const override { return ! m_link_out_assist.empty(); }

    void notify_deleted(ConnectableDeleteNotifier * l) override {
        BaseDataContainer * data = dynamic_cast<BaseDataContainer * >(l);
        if (data == NULL) return;

        if (data == getInLinked()) delInput(data);
        else {
            auto it = m_link_out_assist.find(data);
            if (it!=m_link_out_assist.cend()) delOutput(data);
        }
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

        for (auto it=m_link_out_assist.cbegin();it!=m_link_out_assist.cend();it++) {
            it->second->update();
        }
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

        data->copyVoidValueToData(this);
    }

    void copyVoidValueToData(BaseParams * data) const override {
        if (dynamic_cast<SofaParamsWrapper*>(data)) {
            std::cerr << "You are trying to copy data(void) in assist to a sofa data. This should be handeled by sofa !" << std::endl;
            return; //this should be handeled by sofa
        }

        data->copyVoidValueFromData((BaseDataContainer *) this);
    }

    core::InternalDataContainer & internalData() override { return m_internalData; }

    const std::type_info& getTypeInfo() const {
        return *m_sofa_data->getValueTypeInfo()->type_info();
    }

    void endEdit() override { m_sofa_data->endEditVoidPtr(); }

    void update() override {
        std::cerr << "UPDATE IS CALLED in SofaDataLinkIn " << std::endl;
    }

    sofa::core::objectmodel::BaseData * getData() { return m_sofa_data; }

//    void save_connection(core::helper::TreeElement::SPtr parent) {
//        if (m_link_in_assist) {
//            core::helper::TreeElement::SPtr connection = core::helper::TreeElement::create("Connection");
//            if (doSaveConnection(connection, this, "src", "INPUT") && doSaveConnection(connection, m_link_in_assist->getAssistData(), "dst", "OUTPUT"))
//                parent->insertEndChild(connection);
//        }

//        for (auto it=m_link_out_assist.cbegin();it!=m_link_out_assist.cend();it++) {
//            core::helper::TreeElement::SPtr connection = core::helper::TreeElement::create("Connection");
//            if (doSaveConnection(connection, this, "src", "OUTPUT") && doSaveConnection(connection, it->first, "dst", "INPUT")) {
//                parent->insertEndChild(connection);
//            }
//        }
//    }

    std::string getDefaultValueString() const override { return ""; }

    BaseAssistSofaInput::SPtr getLinkIn() { return m_link_in_assist; }

private:
    sofa::core::objectmodel::BaseData * m_sofa_data;
    core::InternalDataContainer m_internalData;
    unsigned m_nmodifs;
    core::LocalTask m_task_update;

    BaseAssistSofaInput::SPtr m_link_in_assist;
    std::map<BaseConnectable*,BaseAssistSofaOutput::SPtr> m_link_out_assist;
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
