#pragma once

#include <sofa/core/objectmodel/BaseObject.h>
#include <sofa/core/objectmodel/DataFileName.h>
#include <sofa/type/vector.h>

namespace assist::sofaplugin {

/** SOFA-facing adapter for index files used by archived XML mesh subsets. */
class AssistIndexFileLoader final : public sofa::core::objectmodel::BaseObject {
public:
    SOFA_CLASS(AssistIndexFileLoader, sofa::core::objectmodel::BaseObject);

    sofa::core::objectmodel::DataFileName d_filename;
    sofa::core::objectmodel::Data<sofa::type::vector<int>> d_indices;

    AssistIndexFileLoader();
    void init() override;
};

} // namespace assist::sofaplugin
