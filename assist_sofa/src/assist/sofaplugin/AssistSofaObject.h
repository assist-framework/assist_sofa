#pragma once

#include <sofa/core/objectmodel/BaseData.h>
#include <assist/sofaplugin/SofaDataWrapper.h>
#include <assist/core/Context.h>
#include <boost/intrusive_ptr.hpp>

namespace assist::sofaplugin {

class BaseAssistSofaObject : public virtual sofa::core::objectmodel::Base, public core::BaseLinkContainer, public core::LocalTask::TaskContainer, public core::ParamsContainer, public core::InternalDataOwner  {
protected:

    std::map<sofa::core::objectmodel::BaseData*,sofaplugin::SofaParamsWrapper::SPtr> m_exported_data;

    std::set<std::shared_ptr<sofaplugin::SofaParamsWrapper> > m_wrap_sofa_data;
    std::vector<core::BaseDataOut::SPtr > m_data_out;
    std::vector<core::BaseDataLinkIn::SPtr > m_links_input;
    std::vector<core::BaseDataLinkOut::SPtr > m_links_output;
    std::vector<core::BaseDataLinkInOut::SPtr > m_links_inoutput;
    std::vector<core::BaseDataListInput::SPtr > m_links_listinput;
    std::vector<core::BaseSignalIn::SPtr > m_links_signal_in;

    core::InternalDataContainer m_internalData;

public:

//    typedef sofa::core::objectmodel::Base::SPtr SPtr;
    typedef boost::intrusive_ptr<BaseAssistSofaObject> SPtr;

//    typedef boost::intrusive_ptr<BaseAssistSofaObject> SPtr;
//    typedef std::shared_ptr<BaseAssistSofaObject> SPtr;
//    typedef std::weak_ptr<BaseAssistSofaObject> WPtr;

    BaseAssistSofaObject()
    : m_internalData(this)
    {}

    virtual ~BaseAssistSofaObject() {}

    static inline SPtr toAssist(sofa::core::objectmodel::BaseObject::SPtr obj);

    virtual sofa::core::objectmodel::BaseObject * getSofa() = 0;

    virtual const std::string & getName() const = 0;

    virtual std::string getClassName() const = 0;

    virtual std::string getPathName() const = 0;

    const sofa::type::vector<sofa::core::objectmodel::BaseData*> & getDataFields() { return getSofa()->getDataFields(); }

    bool is_exported(sofa::core::objectmodel::BaseData* d) {
        return m_exported_data.find(d) != m_exported_data.cend();
    }

    SofaParamsWrapper::SPtr export_wrapper(sofa::core::objectmodel::BaseData* d) {
        auto it = m_exported_data.find(d);
        if (it == m_exported_data.cend()) {
            auto res = sofaplugin::SofaParamsWrapper::SPtr(new sofaplugin::SofaParamsWrapper(d));
            m_exported_data[d] = res;
            return res;
        }
        return it->second;
    }

    void delete_wrapper(sofa::core::objectmodel::BaseData* d) {
        m_exported_data.erase(d);
    }

    SofaParamsWrapper::WPtr getWrapper(sofa::core::objectmodel::BaseData* d) {
        auto it = m_exported_data.find(d);
        if (it == m_exported_data.cend()) return SofaParamsWrapper::WPtr();
        return it->second;
    }

    const std::map<sofa::core::objectmodel::BaseData*,sofaplugin::SofaParamsWrapper::SPtr> & getWrapperMap() {
        return m_exported_data;
    }

    core::ConnectableIterator::SPtr getConnectableIterator() {
        return core::ConnectableIterator::SPtr(new core::ConnectableIterator({core::ConnectableIterator::create_container(m_wrap_sofa_data),
                                                                              core::ConnectableIterator::create_container(m_data_out),
                                                                              core::ConnectableIterator::create_container(m_links_input),
                                                                              core::ConnectableIterator::create_container(m_links_output),
                                                                              core::ConnectableIterator::create_container(m_links_inoutput),
                                                                              core::ConnectableIterator::create_container(m_links_listinput),
                                                                              core::ConnectableIterator::create_container(m_links_signal_in),
                                                                              core::ConnectableIterator::create_container(m_signals)}));

    }


    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    virtual void notify_connection(core::BaseConnectable * ,core::BaseConnectable * ) {}

    virtual void notify_disconnection(core::BaseConnectable * ,core::BaseConnectable * ) {}

    virtual core::InternalDataContainer & internalData() { return m_internalData; }

    const std::vector<core::BaseDataOut::SPtr> & getDataOut() const { return m_data_out; }

    const std::vector<std::shared_ptr<core::BaseDataLinkIn>> & getInputLinks() const { return m_links_input; }

    const std::vector<std::shared_ptr<core::BaseDataLinkOut>> & getOutputLinks() const { return m_links_output; }

    const std::vector<std::shared_ptr<core::BaseDataLinkInOut>> & getInOutputLinks() const { return m_links_inoutput; }

    const std::vector<std::shared_ptr<core::BaseSignalIn>> & getInputSignals() const { return m_links_signal_in; }

    const std::vector<std::shared_ptr<core::BaseDataListInput>> & getDataListInput() const { return m_links_listinput; }

    virtual void registerConnectable(core::BaseConnectable * l) override {
        if (auto c = dynamic_cast<core::BaseDataOut*>(l)) registerDataOut(c);
        else if (auto c = dynamic_cast<core::BaseDataLinkIn*>(l)) registerInputLink(c);
        else if (auto c = dynamic_cast<core::BaseDataLinkOut*>(l)) registerOutputLink(c);
        else if (auto c = dynamic_cast<core::BaseDataLinkInOut*>(l)) registerInOutputLink(c);
        else if (auto c = dynamic_cast<core::BaseSignalIn*>(l)) registerInputSignal(c);
        else if (auto c = dynamic_cast<core::BaseDataListInput*>(l)) registerListInput(c);
    }

    virtual void unregisterConnectable(core::BaseConnectable * l) override {
//        clearLinkFromTasks(l);
        if (auto c = dynamic_cast<core::BaseDataOut*>(l)) unregisterDataOut(c);
        else if (auto c = dynamic_cast<core::BaseDataLinkIn*>(l)) unregisterInputLink(c);
        else if (auto c = dynamic_cast<core::BaseDataLinkOut*>(l)) unregisterOutputLink(c);
        else if (auto c = dynamic_cast<core::BaseDataLinkInOut*>(l)) unregisterInOutputLink(c);
        else if (auto c = dynamic_cast<core::BaseSignalIn*>(l)) unregisterInputSignal(c);
        else if (auto c = dynamic_cast<core::BaseDataListInput*>(l)) unregisterListInput(c);
    }

//    inline core::InitSignalOut initSignal(core::BaseSignalOut * /*l*/, const char * name, const char * help) {
//        return core::InitSignalOut(name,help,this);
//    }


//    inline core::InitSignalIn initSignal(core::BaseSignalIn * /*l*/, const char * name, const char * help) {
//        return core::InitSignalIn(name,help,this);
//    }

//    template<class T>
//    inline core::BaseInitLink initLink(DataLinkIn<T> * /*l*/, const char * name, const char * help) {
//        return core::BaseInitLink(name,help,this);
//    }

//    template<class T>
//    inline core::BaseInitLink initLink(DataLinkOut<T> * /*l*/, const char * name, const char * help) {
//        return core::BaseInitLink(name,help,this);
//    }

//    template<class T>
//    inline core::TInitLinkVal<T> initLink(DataLinkInOut<T> * /*l*/, const T & v, const char * name, const char * help) {
//        return core::TInitLinkVal<T>(name,v,help,this);
//    }

//    template<class T>
//    inline core::TInitLinkRef<T> initLink(DataLinkInOut<T> * /*l*/, const char * name, const char * help) {
//        return core::TInitLinkRef<T>(name,help,this);
//    }


//    template<class T>
//    inline core::BaseInitLink initLink(DataListInput<T> * /*l*/, const char * name, const char * help) {
//        return core::BaseInitLink(name,help,this);
//    }

//    template<class T>
//    inline core::InitParamsValue<T> initParams(Params<T> * , const T & v, const char * name, const char * help) {
//        return core::InitParamsValue<T>(v,name,help,this);
//    }

//    template<class T>
//    inline core::InitParams<T> initParams(Params<T> * , const char * name, const char * help) {
//        return core::InitParams<T>(name,help,this);
//    }

//    template<class T>
//    inline core::InitDataOutValue<T> initDataOut(DataOut<T> * , const T & v, const char * name, const char * help) {
//        return core::InitDataOutValue<T>(v,name,help,this);
//    }

//    template<class T>
//    inline core::InitDataOut<T> initDataOut(DataOut<T> * , const char * name, const char * help) {
//        return core::InitDataOut<T>(name,help,this);
//    }

protected:
    template<class T>
    inline typename std::weak_ptr<T> getObjectFromName(std::string name,const std::vector<std::shared_ptr<T> > & vec) const {
        for (auto it=vec.cbegin();it!=vec.cend();it++) {
            if ((*it)->getName() == name) return (*it);
        }
        return typename std::weak_ptr<T>();
    }

    std::weak_ptr<core::BaseDataLinkIn> getInputLink(const std::string & name) {
        return getObjectFromName(name,m_links_input);
    }

    std::weak_ptr<core::BaseDataLinkOut> getOutputLink(const std::string & name) {
        return getObjectFromName(name,m_links_output);
    }

    std::weak_ptr<core::BaseDataLinkInOut> getInOutputLink(const std::string & name) {
        return getObjectFromName(name,m_links_inoutput);
    }

    std::weak_ptr<core::BaseSignalIn> getInputSignal(const std::string & name) {
        return getObjectFromName(name,m_links_signal_in);
    }

    std::weak_ptr<core::BaseDataListInput> getDataListInput(const std::string & name) {
        return getObjectFromName(name,m_links_listinput);
    }

    void registerDataOut(core::BaseDataOut * l) {
        for (auto it=m_data_out.cbegin();it!=m_data_out.cend();it++) {
            if ((*it).get() == l) return;
        }

        if (l->getOwner()!=NULL)
            l->getOwner()->unregisterConnectable(l);

        m_data_out.push_back(l->createShared());
        l->setOwner(this);
    }

    void registerInputLink(core::BaseDataLinkIn * l) {
        for (auto it=m_links_input.cbegin();it!=m_links_input.cend();it++) {
            if ((*it).get() == l) return;
        }

        if (l->getOwner()!=NULL)
            l->getOwner()->unregisterConnectable(l);

        m_links_input.push_back(l->createShared());
        l->setLinkOwner(this);
    }

    void registerOutputLink(core::BaseDataLinkOut * l) {
        for (auto it=m_links_output.cbegin();it!=m_links_output.cend();it++) {
            if ((*it).get() == l) return;
        }

        if (l->getOwner()!=NULL)
            l->getOwner()->unregisterConnectable(l);

        m_links_output.push_back(l->createShared());
        l->setLinkOwner(this);
    }

    void registerInOutputLink(core::BaseDataLinkInOut * l) {
        for (auto it=m_links_inoutput.cbegin();it!=m_links_inoutput.cend();it++) {
            if ((*it).get() == l) return;
        }

        if (l->getOwner()!=NULL)
            l->getOwner()->unregisterConnectable(l);

        m_links_inoutput.push_back(l->createShared());
        l->setLinkOwner(this);
    }

    void registerInputSignal(core::BaseSignalIn * l) {
        for (auto it=m_links_signal_in.cbegin();it!=m_links_signal_in.cend();it++) {
            if ((*it).get() == l) return;
        }

        if (l->getOwner()!=NULL)
            l->getOwner()->unregisterConnectable(l);

        m_links_signal_in.push_back(l->createShared());
        l->setLinkOwner(this);
    }

    void registerListInput(core::BaseDataListInput * l) {
        for (auto it=m_links_listinput.cbegin();it!=m_links_listinput.cend();it++) {
            if ((*it).get() == l) return;
        }

        if (l->getOwner()!=NULL)
            l->getOwner()->unregisterConnectable(l);

        m_links_listinput.push_back(l->createShared());
        l->setLinkOwner(this);
    }

    void unregisterDataOut(core::BaseDataOut * l) {
        for (auto it=m_data_out.cbegin();it!=m_data_out.cend();it++) {
            if ((*it).get() == l) {
                m_data_out.erase(it);
                return;
            }
        }
    }

    void unregisterInputLink(core::BaseDataLinkIn * l) {
        for (auto it=m_links_input.cbegin();it!=m_links_input.cend();it++) {
            if ((*it).get() == l) {
                m_links_input.erase(it);
                return;
            }
        }
    }

    void unregisterOutputLink(core::BaseDataLinkOut * l) {
        for (auto it=m_links_output.cbegin();it!=m_links_output.cend();it++) {
            if ((*it).get() == l) {
                m_links_output.erase(it);
                return;
            }
        }
    }

    void unregisterInOutputLink(core::BaseDataLinkInOut * l) {
        for (auto it=m_links_inoutput.cbegin();it!=m_links_inoutput.cend();it++) {
            if ((*it).get() == l) {
                m_links_inoutput.erase(it);
                return;
            }
        }
    }

    void unregisterInputSignal(core::BaseSignalIn * l) {
        for (auto it=m_links_signal_in.cbegin();it!=m_links_signal_in.cend();it++) {
            if ((*it).get() == l) {
                m_links_signal_in.erase(it);
                return;
            }
        }
    }

    void unregisterListInput(core::BaseDataListInput * l) {
        for (auto it=m_links_listinput.cbegin();it!=m_links_listinput.cend();it++) {
            if ((*it).get() == l) {
                m_links_listinput.erase(it);
                return;
            }
        }
    }
};

class SofaObject : public virtual BaseAssistSofaObject, public virtual sofa::core::objectmodel::BaseObject {
public:

    SOFA_CLASS(SofaObject,sofa::core::objectmodel::BaseObject);

    SofaObject(sofa::core::objectmodel::BaseObject * obj)
    : BaseAssistSofaObject()
    , m_sofa_object(obj) {
        obj->addSlave(this);
    }

    sofa::core::objectmodel::BaseObject * getSofa() override { return m_sofa_object; }

    const std::string & getName() const { return m_sofa_object->getName(); }

    std::string getClassName() const { return m_sofa_object->getClassName(); }

    std::string getPathName() const override { return m_sofa_object->getPathName(); }

private:
    sofa::core::objectmodel::BaseObject * m_sofa_object;//do not increment counter of SPtr in sofa ==> everithing will be delete as soon as the sofa object disapears
};


template<class SOFA_TYPE>
class AssistSofaObject : public BaseAssistSofaObject, public SOFA_TYPE {
public:

    typedef typename SOFA_TYPE::SPtr SPtr;
    typedef AssistSofaObject<SOFA_TYPE> AssistSofa;

    sofa::core::objectmodel::BaseObject * getSofa() override { return this; }

    const std::string & getName() const override { return SOFA_TYPE::getName(); }

    std::string getClassName() const override { return SOFA_TYPE::getClassName(); }

    std::string getPathName() const override { return SOFA_TYPE::getPathName(); }

    inline core::InitSignalOut initSignal(core::BaseSignalOut * /*l*/, const char * name, const char * help) {
        return core::InitSignalOut(name,help,this);
    }

    inline core::InitSignalIn initSignal(core::BaseSignalIn * /*l*/, const char * name, const char * help) {
        return core::InitSignalIn(name,help,this);
    }

    inline sofa::core::BaseLink::BaseInitLink initLink(const char * name, const char * help) {
        return SOFA_TYPE::initlink(name,help);
    }

    template<class T>
    inline core::BaseInitLink initLink(DataLinkIn<T> * /*l*/, const char * name, const char * help) {
        return core::BaseInitLink(name,help,this);
    }

    template<class T>
    inline core::BaseInitLink initLink(DataLinkOut<T> * /*l*/, const char * name, const char * help) {
        return core::BaseInitLink(name,help,this);
    }

    template<class T>
    inline core::TInitLinkVal<T> initLink(DataLinkInOut<T> * /*l*/, const T & v, const char * name, const char * help) {
        return core::TInitLinkVal<T>(name,v,help,this);
    }

    template<class T>
    inline core::TInitLinkRef<T> initLink(DataLinkInOut<T> * /*l*/, const char * name, const char * help) {
        return core::TInitLinkRef<T>(name,help,this);
    }


    template<class T>
    inline core::BaseInitLink initLink(DataListInput<T> * /*l*/, const char * name, const char * help) {
        return core::BaseInitLink(name,help,this);
    }

    template<class T>
    inline core::InitParamsValue<T> initParams(Params<T> * , const T & v, const char * name, const char * help) {
        return core::InitParamsValue<T>(v,name,help,this);
    }

    template<class T>
    inline core::InitParams<T> initParams(Params<T> * , const char * name, const char * help) {
        return core::InitParams<T>(name,help,this);
    }

    template<class T>
    inline core::InitDataOutValue<T> initDataOut(DataOut<T> * , const T & v, const char * name, const char * help) {
        return core::InitDataOutValue<T>(v,name,help,this);
    }

    template<class T>
    inline core::InitDataOut<T> initDataOut(DataOut<T> * , const char * name, const char * help) {
        return core::InitDataOut<T>(name,help,this);
    }
};


inline BaseAssistSofaObject::SPtr BaseAssistSofaObject::toAssist(sofa::core::objectmodel::BaseObject::SPtr obj) {
    auto res = sofa::core::objectmodel::SPtr_dynamic_cast<BaseAssistSofaObject>(obj);
    if (res) return res;

    for (auto it=obj->getSlaves().cbegin();it!=obj->getSlaves().cend();it++) {
        if (auto res = sofa::core::objectmodel::SPtr_dynamic_cast<BaseAssistSofaObject>(*it)) {
            return res;
        }
    }

    BaseAssistSofaObject::SPtr assist_id(new SofaObject(obj.get()));
    return assist_id;
}

}

