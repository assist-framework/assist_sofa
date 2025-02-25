#pragma once

#include <sofa/core/objectmodel/BaseData.h>
#include <assist/sofaplugin/SofaDataWrapper.h>
#include <assist/sofaplugin/SofaObject.h>

namespace assist::sofaplugin {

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

