#pragma once

#include <sofa/core/objectmodel/BaseData.h>
#include <assist/sofaplugin/SofaDataWrapper.h>
#include <assist/core/Context.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/core/model/InternalData.h>

namespace assist::sofaplugin {

// class AssistSofaContext : public core::InternalData {
// public:

//     typedef std::shared_ptr<AssistSofaContext> SPtr;

//     static AssistSofaContext::SPtr getContext() {
//         return core::Context::getRootContext()->internalData().get_or_create<AssistSofaContext>();
//     }

//     static bool is_exported(sofa::core::objectmodel::BaseData* d) {
//         auto c = getContext();
//         return c->m_exported_data.find(d) != c->m_exported_data.cend();
//     }

//     static SofaParamsWrapper::SPtr export_wrapper(sofa::core::objectmodel::BaseData* d) {
//         auto c = getContext();

//         auto it = c->m_exported_data.find(d);
//         if (it == c->m_exported_data.cend()) {
//             auto res = sofaplugin::SofaParamsWrapper::SPtr(new sofaplugin::SofaParamsWrapper(d));
//             c->m_exported_data[d] = res;
//             return res;
//         }
//         return it->second;
//     }

//     static void delete_wrapper(sofa::core::objectmodel::BaseData* d) {
//         auto c = getContext();
//         c->m_exported_data.erase(d);
//     }

//     static SofaParamsWrapper::WPtr getWrapper(sofa::core::objectmodel::BaseData* d) {
//         auto c = getContext();
//         auto it = c->m_exported_data.find(d);
//         if (it == c->m_exported_data.cend()) return SofaParamsWrapper::WPtr();
//         return it->second;
//     }

//     static const std::map<sofa::core::objectmodel::BaseData*,sofaplugin::SofaParamsWrapper::SPtr> & getWrapperMap() {
//         auto c = getContext();
//         return c->m_exported_data;
//     }

// private:
//     std::map<sofa::core::objectmodel::BaseData*,sofaplugin::SofaParamsWrapper::SPtr> m_exported_data;
// };


}

