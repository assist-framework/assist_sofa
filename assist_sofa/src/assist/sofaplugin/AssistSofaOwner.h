#pragma once

#include <sofa/core/objectmodel/BaseData.h>
#include <assist/sofaplugin/SofaDataWrapper.h>

namespace assist::sofaplugin {

class AssistSofaOwner {
public:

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

    const std::map<sofa::core::objectmodel::BaseData*,sofaplugin::SofaParamsWrapper::SPtr> & getWrapperMap() { return m_exported_data; }

private:
    std::map<sofa::core::objectmodel::BaseData*,sofaplugin::SofaParamsWrapper::SPtr> m_exported_data;
};


}

