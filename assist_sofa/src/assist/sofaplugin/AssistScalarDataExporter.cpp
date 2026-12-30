#include <assist/sofaplugin/AssistScalarDataExporter.h>

#include <sofa/core/ObjectFactory.h>
#include <sofa/simulation/AnimateEndEvent.h>

namespace assist::sofaplugin {

AssistScalarDataExporter::AssistScalarDataExporter()
    : d_filename(initData(&d_filename, "filename", "Output file name"))
    , d_data(initData(&d_data, "data", "Scalar value to export"))
    , d_export_at_end(initData(&d_export_at_end, false, "exportAtEnd", "Export only during cleanup"))
{
    f_listening.setValue(true);
}

AssistScalarDataExporter::~AssistScalarDataExporter()
{
    cleanup();
}

void AssistScalarDataExporter::init()
{
    const auto& filename = d_filename.getFullPath();
    if (filename.empty())
        return;
    m_output.open(filename);
    if (!m_output.is_open())
        msg_error() << "Cannot create output file " << filename;
}

void AssistScalarDataExporter::writeValue()
{
    if (m_output.is_open())
        m_output << d_data.getValue() << '\n';
}

void AssistScalarDataExporter::handleEvent(sofa::core::objectmodel::Event* event)
{
    if (!d_export_at_end.getValue() && dynamic_cast<sofa::simulation::AnimateEndEvent*>(event))
        writeValue();
}

void AssistScalarDataExporter::cleanup()
{
    if (!m_output.is_open())
        return;
    if (d_export_at_end.getValue())
        writeValue();
    m_output.close();
}

namespace {
[[maybe_unused]] const bool registered = [] {
    sofa::core::ObjectRegistrationData registration(
        "Export scalar SOFA Data without MechanicalState-dependent template selection");
    registration.add<AssistScalarDataExporter>();
    sofa::core::ObjectFactory::getInstance()->registerObjects(registration);
    return true;
}();
} // namespace

} // namespace assist::sofaplugin
