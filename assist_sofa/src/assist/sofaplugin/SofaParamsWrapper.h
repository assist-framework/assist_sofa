#pragma once

#include <sofa/core/objectmodel/DataCallback.h>
#include <sofa/core/objectmodel/BaseContext.h>
#include <sofa/core/objectmodel/BaseContext.h>
#include <sofa/defaulttype/typeinfo/NameOnlyTypeInfo.h>

#include <assist/core/model/tasks/TaskInputs.h>
#include <assist/core/model/tasks/TaskRequirements.h>
#include <assist/core/factory/TypeConvFactory.h>
#include <assist/sofaplugin/AssistSofaConvFactory.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/SofaFactory.h>

namespace assist::sofaplugin {

template<class T>
class ConvTypeWrapper;

class AssistSofaParamsWrapper : public core::DataForceCast {
public:

    typedef std::shared_ptr<AssistSofaParamsWrapper> SPtr;

    class BaseAssistSofaInput : public Allocator {
    public:
        typedef std::shared_ptr<BaseAssistSofaInput> SPtr;

        BaseAssistSofaInput(AssistSofaParamsWrapper * owner,core::BaseDataSignal * d)
        : m_owner(owner)
        , m_input(d) {

            m_trampoline = core::make_trampoline<&BaseAssistSofaInput::do_update>(this);

            m_input->add_delete_callback(this,[this]() { m_owner->delInput(); });
            m_input->signal_modification.add_callback_on_event(this,m_trampoline);
        }

        Sentinelle destroySentinelle() const override { return Sentinelle(this); }

        ~BaseAssistSofaInput() override {
            destroySentinelle();
            m_input->del_delete_callback(this);
            m_input->signal_modification.del_callback_on_event(m_trampoline);
        }

        core::BaseDataSignal * getAssistData() { return m_input; }

        virtual void update() = 0;

    protected:
        void do_update(core::TaskEvent_Modification *) {
            update();
        }

        AssistSofaParamsWrapper * m_owner;
        core::BaseDataSignal * m_input;
        core::TypeConvFactory::TypeConvEntry::SPtr m_entry;
        core::Trampoline<core::TaskEvent_Modification> m_trampoline;

    };

    class AssistSofaInputCopyFactoryWrapper : public BaseAssistSofaInput {
    public:

        typedef std::shared_ptr<AssistSofaInputCopyFactoryWrapper> SPtr;

        AssistSofaInputCopyFactoryWrapper(AssistSofaParamsWrapper * owner,core::BaseDataSignal * d)
        : BaseAssistSofaInput(owner,d) {}

        void update() override {
            const auto& sourceType = m_input->getDataTypeInfo();
            const auto& targetType =
                *m_owner->getData()->getValueTypeInfo()->type_info();

            if (sourceType == targetType) {
                m_input->copyVoidValueToData(m_owner);
                return;
            }

            // Registered Assist/SOFA conversions are real value conversions,
            // not ABI-compatible casts.  In particular, an Assist Rigid is
            // connected to a SOFA vector<RigidCoord> in historical scenes.
            // Pretending that the vector storage is a Rigid corrupts the
            // vector object and used to surface as std::bad_alloc.
            void* target = m_owner->beginEditVoid();
            m_entry = core::TypeConvFactory::getEntry(
                sourceType, m_input->getValueVoid(), targetType, target);
            if (m_entry) {
                m_entry->conv(m_input->getValueVoid(), target);
            } else {
                std::cerr << "[AssistSofaParamsWrapper] Missing registered "
                             "conversion from "
                          << core::helper::NameDecoder::decodeFullName(sourceType)
                          << " to "
                          << core::helper::NameDecoder::decodeFullName(targetType)
                          << std::endl;
            }
            m_owner->endEdit();
        }
    };

    AssistSofaParamsWrapper(core::BaseConnectableOwner * o, sofa::core::objectmodel::BaseData * d)
    : m_owner(o)
    , m_sofa_data(d)
    , m_link_in_assist(NULL)
    {
        addFlag(NO_SAVE);
        if (m_sofa_data) {
            m_sofa_callback.addInputs({m_sofa_data});
            m_sofa_callback.addCallback([this]() { notifyEndEdit(); });
        }
        update_validity();
    }


    Sentinelle destroySentinelle() const override { return Sentinelle(this); }

    ~AssistSofaParamsWrapper() override {
        destroySentinelle();
        if (m_sofa_data) m_sofa_callback.delInput(m_sofa_data);
        delInput();
    }

    void invalidateSofaData(bool destroyedBySofa = false) {
        if (!m_sofa_data) return;

        // Connected Assist data copy the last SOFA value when they disconnect.
        // Notify them while BaseData is still alive; clearing m_sofa_data first
        // makes their BaseConnectableData::disconnect() dereference nullptr.
        destroySentinelle();

        // If SOFA is already destroying BaseData, DDGNode::~DDGNode() is
        // removing its outputs, including m_sofa_callback. Calling delInput()
        // here would modify the same DDG graph during its destruction.
        // Only detach explicitly when Assist releases a live SOFA wrapper.
        if (!destroyedBySofa) m_sofa_callback.delInput(m_sofa_data);
        if (m_link_in_assist) {
            m_link_in_assist->del_delete_callback(this);
            m_link_in_assist.reset();
        }
        m_sofa_data = nullptr;
        update_validity();
    }

    core::BaseConnectableOwner * getConnectableOwner() const override { return m_owner; }

    BaseDataSignal * getLinked() const override {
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

        return toAssistData(target);
        // for (auto it=target->getOutputs().cbegin();it!=target->getOutputs().cend();it++) {
        //     if (AssistSofaParamsWrapper * c = dynamic_cast<AssistSofaParamsWrapper *>(*it))
        //         return c;
        // }

        // return NULL;
    }

    Iterable<BaseConnectable> connectedTo() const override {
        if (getLinked()) return core::makeSingleIterable<BaseConnectable>(getLinked());
        else return core::makeEmptyIterable<BaseConnectable>();
    }

    bool canConnect(BaseDataSignal *l, std::stringstream* err = nullptr) const override {
        if (l == NULL) {
            if (err) *err << "Connection failed: source signal is null.";
            return false;
        }
        if (! can_validate_input_path(l)) {
            if (err) *err << "cannot validate input path";
            return false;
        }

        // Compare the actual source signal against the underlying SOFA Data.
        // Comparing the SOFA wrapper with itself incorrectly accepts/rejects
        // unrelated Assist types and bypasses registered conversions.
        const auto& sourceType = l->getDataTypeInfo();
        const auto& targetType = *m_sofa_data->getValueTypeInfo()->type_info();
        if (sourceType == targetType) {
            return true;
        }

        if (AssistSofaConvFactory::canCast(sourceType, targetType)) {
            return true;
        }

        if (err) {
            *err << "Connection failed: incompatible signal types. "
                 << "sourceType=" << core::helper::NameDecoder::decodeFullName(l->getDataTypeInfo())
                 << ", targetType=" << core::helper::NameDecoder::decodeFullName(getDataTypeInfo())
                 << ". No valid cast or direct match found.";
        }

        return false;
    }

    void connect(BaseDataSignal * l) override {
        if (l == NULL) return;

        if (AssistSofaParamsWrapper * sofa = dynamic_cast<AssistSofaParamsWrapper*>(l)) {
            delInput();
            validate_input_path(l);
            m_sofa_data->setParent(sofa->getData());
        } else if (l->getDataTypeInfo() == *m_sofa_data->getValueTypeInfo()->type_info()) {
            delInput();
            validate_input_path(l);
            m_link_in_assist = BaseAssistSofaInput::SPtr(new AssistSofaInputCopyFactoryWrapper(this,l));
            m_link_in_assist->update();

            m_link_in_assist->add_delete_callback(this,[this]() {
                delInput();
                notifyConnectionStateChanged();
            });
        } else if (AssistSofaConvFactory::canCast(
                       l->getDataTypeInfo(),
                       *m_sofa_data->getValueTypeInfo()->type_info())) {
            delInput();
            validate_input_path(l);
            m_link_in_assist = BaseAssistSofaInput::SPtr(new AssistSofaInputCopyFactoryWrapper(this,l));
            m_link_in_assist->update();

            m_link_in_assist->add_delete_callback(this,[this]() {
                delInput();
                notifyConnectionStateChanged();
            });
        }/* else if (core::TypeConvFactory::hasInputOutput(l->getTypeInfo(),*m_sofa_data->getValueTypeInfo()->type_info())) {
            delInput();
            m_link_in_assist = BaseAssistSofaInput::SPtr(new AssistSofaInputTypeConvWrapper(this,l));
            m_link_in_assist->update();

            m_link_in_assist->add_delete_callback(this,[this]() {
                delInput();
                notifyConnectionStateChanged();
            });
        }*/
        // SOFA's parentData and Assist copy adapters are now finalized.
        // This also repairs the public proxy when the old input was replaced.
        notifyConnectionStateChanged(l);
    }

    void disconnect(BaseDataSignal * l) override {
        auto* previous = getLinked();
        if (!previous || (l && previous != l)) return;
        if (m_link_in_assist) delInput();
        else if (m_sofa_data) m_sofa_data->parentData.unSet();
        notifyConnectionStateChanged(previous);
    }

    bool isLocalValid() const override {
        return true;
    }

    bool isConnected(const BaseDataSignal * l) const override {
        return getLinked() == l;
    }

    bool canForceCast(const std::type_info & t) override {
        return AssistSofaConvFactory::canCast(getDataTypeInfo(),t);
    }

    // bool canAddOutput(const std::type_info & info) const {
    //     // if (l==NULL) return false;
    //     //        if (dynamic_cast<SofaParamsWrapper *>(l)) return false; //in this case thats the input (l) that will accept the connection
    //     //        return l->getTypeInfo() == getTypeInfo() ||
    //     //               core::TypeConvFactory::hasInputOutput(l->getTypeInfo(),*m_sofa_data->getValueTypeInfo()->type_info());

    //     return AssistSofaConvFactory::canCast(info,getTypeInfo());
    // }

    void update_from_assist() {
        if (m_link_in_assist)
            m_link_in_assist->update();
    }

    // void addOutput(BaseConnectable * c) {
    //     auto l = dynamic_cast<core::BaseDataSignal*>(c);
    //     if (l == NULL) return;

    //     if (AssistSofaConvFactory::canCast(l->getTypeInfo(),getTypeInfo())) {
    //         m_force_cast=&l->getTypeInfo();

    //         l->allocator()->add_delete_callback(this,[this,l]{delOutput(l);});

    //         m_force_cast=NULL;
    //     }
    // }

    void delInput() {
        if (m_link_in_assist==NULL) return;

        m_sofa_data->parentData.unSet();
        m_link_in_assist->del_delete_callback(this);
        m_link_in_assist = NULL;
    }

    // //nothing to do sofa do not see output on assist
    // void delOutput(BaseConnectable * l) {
    //     if (l!=NULL)
    //         l->allocator()->del_delete_callback(this);
    // }

    const char * getHelp() const override {
        return m_sofa_data->getHelp().c_str();
    }

    /// Notify links that the DGNode has been modified
    void notifyEndEdit() {
        //        m_sofa_data->updateIfDirty();//setDirtyValue();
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

    void setValueString(const std::string & str) override {
        m_sofa_data->read(str);
    }

    const void * getValueVoid() const override {
        return (const void*) m_sofa_data->getValueVoidPtr();
    }

    void * beginEditVoid() override {
        return m_sofa_data->beginEditVoidPtr();
    }

    long getNbModification() const override {
        return m_sofa_data->getCounter();
    }

    void copyVoidValueFromData(BaseData * data) override {
        if (dynamic_cast<AssistSofaParamsWrapper*>(data)) {
            std::cerr << "You are trying to copy data(void) in assist to a sofa data. This should be handeled by sofa !" << std::endl;
            return; //this should be handeled by sofa
        }

        data->copyVoidValueToData(this);
    }

    void copyVoidValueToData(BaseData * data) const override {
        if (dynamic_cast<AssistSofaParamsWrapper*>(data)) {
            std::cerr << "You are trying to copy data(void) in assist to a sofa data. This should be handeled by sofa !" << std::endl;
            return; //this should be handeled by sofa
        }

        data->copyVoidValueFromData((BaseDataSignal *) this);
    }

    void endEdit() override { m_sofa_data->endEditVoidPtr(); }

    void update() { std::cerr << "UPDATE IS CALLED in SofaDataLinkIn " << std::endl; }

    sofa::core::objectmodel::BaseData * getData() { return m_sofa_data; }

    inline core::BaseConnectable * asConnectable() { return this; }

    std::string getDefaultValueString() const override { return m_sofa_data->getDefaultValueString(); }

    BaseAssistSofaInput::SPtr getLinkIn() { return m_link_in_assist; }

    bool updateDataValid() override { return m_sofa_data != nullptr; }

private:
    core::BaseConnectableOwner * m_owner;
    sofa::core::objectmodel::BaseData * m_sofa_data;
    sofa::core::objectmodel::DataCallback m_sofa_callback;
    BaseAssistSofaInput::SPtr m_link_in_assist;

    const std::type_info& getRealDataTypeInfo() const override {
        return *m_sofa_data->getValueTypeInfo()->type_info();
    }
};



}
