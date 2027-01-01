#include <assist/sofaplugin/LegacySofaFlow.h>

#include <assist/core/ObjectFactory.h>

#include <sofa/helper/system/FileRepository.h>
#include <sofa/simulation/Simulation.h>
#include <sofa/simulation/init.h>

namespace assist::sofaplugin {

sofa::core::objectmodel::BaseData* findLegacySofaData(
    const DataSofaSimulation& simulation, const std::string& path)
{
    const auto& root = simulation.getRoot();
    if (!root || path.empty()) return nullptr;
    const auto separator = path.find_last_of('.');
    if (separator == std::string::npos) return nullptr;
    const std::string objectPath = path.substr(0, separator);
    const std::string dataName = path.substr(separator + 1);
    auto* object = root->get<sofa::core::objectmodel::BaseObject>(objectPath);
    return object ? object->findData(dataName) : nullptr;
}

SofaSimulationLoader::SofaSimulationLoader()
    : p_filename(core::make_initializer(static_cast<core::SimpleTaskNode*>(this), core::Filename{}, "filename", "SOFA scene to load"))
    , p_reload(core::make_initializer(static_cast<core::SimpleTaskNode*>(this), false, "reload", "Reload the SOFA scene when requested"))
    , d_simulation(core::make_initializer(static_cast<core::SimpleTaskNode*>(this), DataSofaSimulation{}, "simulation", "Loaded SOFA simulation"))
{}

SofaSimulationLoader::~SofaSimulationLoader()
{
    const auto root = d_simulation.getValue().getRoot();
    if (root) sofa::simulation::node::unload(root);
}

void SofaSimulationLoader::init()
{
    load();
}

void SofaSimulationLoader::load()
{
    const std::string filename = p_filename.getValue();
    if (filename.empty()) return;
    sofa::simulation::core::init();
    auto root = sofa::simulation::node::load(filename);
    if (!root) {
        serr << "Cannot load SOFA scene " << filename << sendl;
        return;
    }
    sofa::helper::system::DataRepository.addLastPath(filename);
    sofa::simulation::node::initRoot(root.get());
    d_simulation.setValue(DataSofaSimulation(std::move(root)));
}

SofaSimulationAnimate::SofaSimulationAnimate()
    : core::TaskInput_OnAnySignal("scheduler", "Signal advancing the nested SOFA simulation")
    , l_simulation(core::make_initializer(static_cast<core::SimpleTaskNode*>(this), "simulation", "Nested SOFA simulation"))
    , d_time(core::make_initializer(static_cast<core::SimpleTaskNode*>(this), 0.0, "time", "Current SOFA simulation time"))
    , p_animate(core::make_initializer(static_cast<core::SimpleTaskNode*>(this), false, "animate", "Advance the simulation on scheduler events"))
{}

void SofaSimulationAnimate::on_any_signal()
{
    if (!p_animate.getValue() || !l_simulation.isConnected()) return;
    const auto& root = l_simulation.getValue().getRoot();
    if (!root) return;
    sofa::simulation::node::animate(root.get(), root->getDt());
    d_time.setValue(root->getTime());
}

FromSofaData::FromSofaData()
    : core::TaskInput_OnAnySignal("scheduler", "Optional sampling signal")
    , l_simulation(core::make_initializer(static_cast<core::SimpleTaskNode*>(this), "simulation", "Nested SOFA simulation"))
    , p_path(core::make_initializer(static_cast<core::SimpleTaskNode*>(this), std::string(), "path", "SOFA object data path"))
    , p_type(core::make_initializer(static_cast<core::SimpleTaskNode*>(this), std::string(), "type", "Archived SOFA/Assist conversion type"))
    , l_data(core::make_initializer(static_cast<core::SimpleTaskNode*>(this), "data", "Converted Assist output"))
{}

void FromSofaData::init() { update(); }
void FromSofaData::on_any_signal() { update(); }

sofa::core::objectmodel::BaseData* FromSofaData::findData() const
{
    return l_simulation.isConnected()
        ? findLegacySofaData(l_simulation.getValue(), p_path.getValue()) : nullptr;
}

void FromSofaData::update()
{
    auto* source = findData();
    auto* target = l_data.getLinked();
    if (!source || !target) return;
    target->setValueString(source->getValueString());
}

ToSofaData::ToSofaData()
    : core::TaskInput_OnAnySignal("scheduler", "Optional transfer signal")
    , l_simulation(core::make_initializer(static_cast<core::SimpleTaskNode*>(this), "simulation", "Nested SOFA simulation"))
    , p_path(core::make_initializer(static_cast<core::SimpleTaskNode*>(this), std::string(), "path", "SOFA object data path"))
    , p_type(core::make_initializer(static_cast<core::SimpleTaskNode*>(this), std::string(), "type", "Archived SOFA/Assist conversion type"))
    , l_data(core::make_initializer(static_cast<core::SimpleTaskNode*>(this), "data", "Assist input to transfer"))
{}

void ToSofaData::init() { update(); }
void ToSofaData::on_any_signal() { update(); }

sofa::core::objectmodel::BaseData* ToSofaData::findData() const
{
    return l_simulation.isConnected()
        ? findLegacySofaData(l_simulation.getValue(), p_path.getValue()) : nullptr;
}

void ToSofaData::update()
{
    auto* target = findData();
    auto* source = l_data.getLinked();
    if (!source || !target) return;
    target->read(source->getValueString());
}

int DataSofaSimulationClass = core::ObjectFactory::RegisterData()
    .add<DataSofaSimulation>("Handle to a SOFA simulation loaded by SofaSimulationLoader.");
int SofaSimulationLoaderClass = core::ObjectFactory::RegisterObject()
    .add<SofaSimulationLoader>("Load an external SOFA scene into an Assist graph.");
int SofaSimulationAnimateClass = core::ObjectFactory::RegisterObject()
    .add<SofaSimulationAnimate>("Advance a loaded SOFA simulation from an Assist scheduler signal.");
int FromSofaDataClass = core::ObjectFactory::RegisterObject()
    .add<FromSofaData>("Read a typed SOFA Data field into an Assist graph.");
int ToSofaDataClass = core::ObjectFactory::RegisterObject()
    .add<ToSofaData>("Write Assist data into a typed SOFA Data field.");
int TypedSofaDataClasses = core::ObjectFactory::RegisterObject()
    .add<FromSofaBoolData>("Read a boolean SOFA Data field.")
    .add<FromSofaVec3Data>("Read a Vec3 array SOFA Data field.")
    .add<FromSofaDoubleArrayData>("Read a scalar array SOFA Data field.")
    .add<FromSofaIntArrayData>("Read an index array SOFA Data field.")
    .add<FromSofaRigidData>("Read a rigid SOFA Data field.")
    .add<FromSofaProjectionData>("Read a projection SOFA Data field.")
    .add<ToSofaBoolData>("Write a boolean SOFA Data field.")
    .add<ToSofaVec3Data>("Write a Vec3 array SOFA Data field.")
    .add<ToSofaDoubleArrayData>("Write a scalar array SOFA Data field.")
    .add<ToSofaIntArrayData>("Write an index array SOFA Data field.")
    .add<ToSofaRigidData>("Write a rigid SOFA Data field.")
    .add<ToSofaProjectionData>("Write a projection SOFA Data field.");
int EmbeddedSofaDataClasses = core::ObjectFactory::RegisterObject()
    .add<FromSofaRootVec3Array>("Read embedded SOFA Vec3 positions into Assist.")
    .add<FromSofaRootTriangles>("Read embedded SOFA triangle indices into Assist.")
    .add<FromSofaRootQuads>("Read embedded SOFA quad indices into Assist.");
int SofaSimulationDrawerClass = core::ObjectFactory::RegisterObject()
    .add<SofaSimulationDrawer>("Expose a loaded SOFA simulation to an optional visual backend.");

} // namespace assist::sofaplugin
