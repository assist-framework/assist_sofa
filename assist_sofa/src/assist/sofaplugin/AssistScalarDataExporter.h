#pragma once

#include <sofa/core/objectmodel/BaseObject.h>
#include <sofa/core/objectmodel/DataFileName.h>

#include <fstream>

namespace assist::sofaplugin {

/** Export a scalar SOFA Data independently of the surrounding MechanicalState type. */
class AssistScalarDataExporter final : public sofa::core::objectmodel::BaseObject {
public:
    SOFA_CLASS(AssistScalarDataExporter, sofa::core::objectmodel::BaseObject);

    sofa::core::objectmodel::DataFileName d_filename;
    sofa::core::objectmodel::Data<double> d_data;
    sofa::core::objectmodel::Data<bool> d_export_at_end;

    AssistScalarDataExporter();
    ~AssistScalarDataExporter() override;

    void init() override;
    void cleanup() override;
    void handleEvent(sofa::core::objectmodel::Event* event) override;

private:
    void writeValue();
    std::ofstream m_output;
};

} // namespace assist::sofaplugin
