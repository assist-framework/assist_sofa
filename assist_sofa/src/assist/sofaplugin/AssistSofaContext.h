#pragma once

#include <sofa/core/objectmodel/BaseData.h>
#include <assist/sofaplugin/SofaDataWrapper.h>
#include <assist/core/Context.h>

namespace assist::sofaplugin {

class BaseSofaObjectWrapper : public core::BaseLinkContainer, public core::LocalTask::TaskContainer, public core::ParamsContainer, public core::InternalDataOwner  {
protected:
    std::vector<std::shared_ptr<core::BaseDataOut> > m_data_out;
    std::vector<std::shared_ptr<core::BaseDataLinkIn> > m_links_input;
    std::vector<std::shared_ptr<core::BaseDataLinkOut> > m_links_output;
    std::vector<std::shared_ptr<core::BaseDataLinkInOut> > m_links_inoutput;
    std::vector<std::shared_ptr<core::BaseDataListInput> > m_links_listinput;
    std::vector<std::shared_ptr<core::BaseSignalIn> > m_links_signal_in;

    core::InternalDataContainer m_internalData;

public:
    typedef std::shared_ptr<BaseSofaObjectWrapper> SPtr;
    typedef std::weak_ptr<BaseSofaObjectWrapper> WPtr;

    BaseSofaObjectWrapper()
    : m_internalData(this) {}

    virtual ~BaseSofaObjectWrapper() {}

    virtual bool isValid() = 0;

    virtual size_t getId() const { return (size_t) this; }

    virtual void notify_connection(core::BaseConnectable * ,core::BaseConnectable * ) {}

    virtual void notify_disconnection(core::BaseConnectable * ,core::BaseConnectable * ) {}

    virtual core::InternalDataContainer & internalData() { return m_internalData; }

    virtual const std::string getClassName() const = 0;

    virtual const std::string & getName() const = 0;

    const std::vector<std::shared_ptr<core::BaseDataOut>> & getDataOut() const { return m_data_out; }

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

    inline core::InitSignalOut initSignal(core::BaseSignalOut * /*l*/, const char * name, const char * help) {
        return core::InitSignalOut(name,help,this);
    }


    inline core::InitSignalIn initSignal(core::BaseSignalIn * /*l*/, const char * name, const char * help) {
        return core::InitSignalIn(name,help,this);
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

template<class SOFA>
class SofaObjectWrapper : public BaseSofaObjectWrapper {
public:

    typedef SOFA SOFA_TYPE;

    SofaObjectWrapper(sofa::core::objectmodel::BaseObject * obj)
    : m_sofa_ptr(dynamic_cast<SOFA*>(obj)) {}

    bool isValid() { return m_sofa_ptr != NULL; }

    const std::type_info & getTypeInfo() const override { return typeid(*m_sofa_ptr); }

    const std::string & getName() const override { return m_sofa_ptr->getName(); }

    const std::string getClassName() const override { return m_sofa_ptr->getClassName(); }

    inline SOFA * getSofa() { return m_sofa_ptr; }

protected:

    SOFA * m_sofa_ptr;
};


class AssistSofaContext : public core::InternalDataContainer::InternalData {
public:

    typedef std::shared_ptr<AssistSofaContext> SPtr;

    static AssistSofaContext::SPtr getContext() {
        return core::Context::getRootContext()->internalData().get_or_create<AssistSofaContext>();
    }

    static bool is_exported(sofa::core::objectmodel::BaseData* d) {
        auto c = getContext();
        return c->m_exported_data.find(d) != c->m_exported_data.cend();
    }

    static SofaParamsWrapper::SPtr export_wrapper(sofa::core::objectmodel::BaseData* d) {
        auto c = getContext();

        auto it = c->m_exported_data.find(d);
        if (it == c->m_exported_data.cend()) {
            auto res = sofaplugin::SofaParamsWrapper::SPtr(new sofaplugin::SofaParamsWrapper(d));
            c->m_exported_data[d] = res;
            return res;
        }
        return it->second;
    }

    static void delete_wrapper(sofa::core::objectmodel::BaseData* d) {
        auto c = getContext();
        c->m_exported_data.erase(d);
    }

    static SofaParamsWrapper::WPtr getWrapper(sofa::core::objectmodel::BaseData* d) {
        auto c = getContext();
        auto it = c->m_exported_data.find(d);
        if (it == c->m_exported_data.cend()) return SofaParamsWrapper::WPtr();
        return it->second;
    }

    static const std::map<sofa::core::objectmodel::BaseData*,sofaplugin::SofaParamsWrapper::SPtr> & getWrapperMap() {
        auto c = getContext();
        return c->m_exported_data;
    }

    static void add_wrapper(sofa::core::objectmodel::BaseObject * obj,BaseSofaObjectWrapper::SPtr w) {
        if (w==NULL) return;

        auto c = getContext();
        if (w->isValid())
            c->m_node_wrapped[obj] = w;
    }

    static bool is_wrapped(sofa::core::objectmodel::BaseObject * obj) {
        auto c = getContext();
        auto it = c->m_node_wrapped.find(obj);
        return (it != c->m_node_wrapped.cend());
    }


    static BaseSofaObjectWrapper::SPtr get_wrapped(sofa::core::objectmodel::BaseObject * obj) {
        auto c = getContext();
        auto it = c->m_node_wrapped.find(obj);
        if (it == c->m_node_wrapped.cend()) return NULL;
        return it->second;
    }

private:
    std::map<sofa::core::objectmodel::BaseData*,sofaplugin::SofaParamsWrapper::SPtr> m_exported_data;
    std::map<sofa::core::objectmodel::BaseObject*,BaseSofaObjectWrapper::SPtr> m_node_wrapped;
};


}

