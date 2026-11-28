#include <assist/core/ObjectFactory.h>
#include <sofa/helper/system/SetDirectory.h>
#include <sofa/helper/system/FileSystem.h>
#include <sofa/simulation/graph/init.h>
#include <sofa/helper/system/FileRepository.h>
#include <sofa/helper/system/PluginManager.h>
#include <filesystem>
#include <string>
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
    auto& pluginRepository = sofa::helper::system::PluginRepository;
    for (const auto& path : {core::helper::PluginRepository::getPluginDirPath(),
                             core::helper::PluginRepository::getLibDirPath()}) {
#if defined(__cpp_char8_t)
        const auto directory = std::filesystem::path(std::u8string(path.begin(), path.end()));
#else
        const auto directory = std::filesystem::u8path(path);
#endif
        if (std::filesystem::is_directory(directory))
            pluginRepository.addFirstPath(path);
    }

#ifdef SOFA_SOURCE_DIR
    const std::filesystem::path sourceDir(QUOTE(SOFA_SOURCE_DIR));
    if (!sourceDir.empty()) {
        for (const auto& path : {sourceDir, sourceDir / "share"}) {
            if (std::filesystem::is_directory(path))
                sofa::helper::system::DataRepository.addLastPath(path.string());
        }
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
