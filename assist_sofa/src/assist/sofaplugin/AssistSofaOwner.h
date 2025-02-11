#pragma once

#include <sofa/core/objectmodel/BaseData.h>
#include <assist/sofaplugin/SofaDataWrapper.h>

namespace assist::sofaplugin {

class AssistSofaOwner {
public:

    bool is_exported(sofa::core::objectmodel::BaseData* d) {
        return m_exported_data.find(d) != m_exported_data.cend();
    }

    void export_data(sofa::core::objectmodel::BaseData* d) {
        if (m_exported_data.find(d) != m_exported_data.cend()) return;;

        m_exported_data[d] = sofaplugin::SofaParamsWrapper::SPtr(new sofaplugin::SofaParamsWrapper(d));
    }

    void hide_data(sofa::core::objectmodel::BaseData* d) {
        m_exported_data.erase(d);
    }

    SofaParamsWrapper::WPtr getWrapper(sofa::core::objectmodel::BaseData* d) {
        auto it = m_exported_data.find(d);
        if (it == m_exported_data.cend()) return SofaParamsWrapper::WPtr();
        return it->second;
    }

private:
    std::map<sofa::core::objectmodel::BaseData*,sofaplugin::SofaParamsWrapper::SPtr> m_exported_data;
};


}

