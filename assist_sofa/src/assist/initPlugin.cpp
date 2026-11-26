#include <assist/core/ObjectFactory.h>
#include <sofa/helper/system/SetDirectory.h>
#include <sofa/helper/system/FileSystem.h>
#include <sofa/simulation/graph/init.h>
#include <sofa/helper/system/FileRepository.h>
#include <sofa/helper/system/PluginManager.h>
#include <filesystem>
#include <sofa/helper/BackTrace.h>
#include <sofa/simulation/Simulation.h>
#include <assist/core/helper/PluginRepository.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/helper/FileRepository.h>

#include <assist/core/helper/AdvancedTimer.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <sofa/helper/system/PluginManager.h>
#include <sofa/simulation/RequiredPlugin.h>

#define QUOTE(x) Q(x)
#define Q(x) #x

namespace sofa::simulation {

extern void registerDefaultVisualManagerLoop(sofa::core::ObjectFactory* factory);
extern void registerDefaultAnimationLoop(sofa::core::ObjectFactory* factory);

}

namespace assist::sofaplugin {

static const bool pluginInitialized = []() {
//#ifdef SOFA_PLUGIN_DIR
    std::string plugin_path = QUOTE(SOFA_PLUGIN_DIR);
    if (!plugin_path.empty()) {
        auto lib_path = std::filesystem::canonical(plugin_path+"/..");
        std::cout << "PLUGIN DIR IS = " << lib_path << std::endl;
        sofa::helper::system::PluginRepository.addFirstPath(lib_path.string());
    }
//#endif

//    sofa::helper::system::PluginRepository.addFirstPath(core::helper::PluginRepository::getPluginDirPath());

#ifdef SOFA_SOURCE_DIR
    std::string source_dir = QUOTE(SOFA_SOURCE_DIR);
    std::cout << "SOFA SOURCE DIR IS = " << source_dir << std::endl;
    if (!source_dir.empty()) {
        sofa::helper::system::DataRepository.addLastPath(std::filesystem::canonical(source_dir).string());
        sofa::helper::system::DataRepository.addLastPath(std::filesystem::canonical(source_dir+"/share/").string());
    }
#endif

//    sofa::simulation::graph::init();
//    sofa::component::initSofaBase();

//    sofa::helper::BackTrace::autodump();

//    if (sofa::simulation::getSimulation() == NULL) {
//        static std::shared_ptr<sofa::simulation::graph::DAGSimulation> the_simu = std::make_shared<sofa::simulation::graph::DAGSimulation>();
//        sofa::simulation::setSimulation(new sofa::simulation::graph::DAGSimulation());
        //this was disable because of sofa change. I hope i won't crash
//    }

//    sofa::helper::curRecordsThread = NULL;

    // Make assets registered by ASSIST plugins available to native SOFA loaders.
    for (const auto & path : core::helper::FileRepository::getSearchPaths()) {
        sofa::helper::system::DataRepository.addLastPath(path);
    }

    if (!core::helper::FileRepository::getScenePath().empty()) {
        std::filesystem::path path(core::helper::FileRepository::getScenePath());
        sofa::helper::system::DataRepository.addLastPath(std::filesystem::canonical(path.parent_path()).string());
    }
//#ifdef PLUGIN_SCENE_DIR
//    auto src_path = std::filesystem::canonical(QUOTE(PLUGIN_SCENE_DIR));
//    sofa::helper::system::DataRepository.addLastPath(src_path);
//    ros::flow
//#endif

//    return 0;

    sofa::helper::system::PluginManager::getInstance().loadPlugin("Sofa.Component");

    // auto plugin_core = sofa::core::objectmodel::New<sofa::simulation::RequiredPlugin>();
    // plugin_core->setName("assist_sofa_Sofa.Simulation.Core");
    // plugin_core->d_pluginName.beginEdit()->push_back(std::string("Sofa.Simulation.Core"));
    // plugin_core->d_pluginName.endEdit();
    // plugin_core->loadPlugin();
    sofa::simulation::registerDefaultVisualManagerLoop(sofa::core::ObjectFactory::getInstance());
    sofa::simulation::registerDefaultAnimationLoop(sofa::core::ObjectFactory::getInstance());

//    sofa::simulation::registerDefaultVisualManagerLoop(sofa::core::ObjectFactory::getInstance());


//    assist::core::helper::PluginRepository::load_plugin("Sofa.Component");
//    sofa::core::ObjectFactory::getInstance()->registerObjectsFromPlugin("Sofa.Component");
    return true;
}();


}
