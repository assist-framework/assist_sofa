#include <ros2/flow/ObjectFactory.h>
#include <sofa/helper/system/SetDirectory.h>
#include <sofa/helper/system/FileSystem.h>
#include <SofaSimulationGraph/init.h>
#include <sofa/helper/system/FileRepository.h>
#include <filesystem>
#include <sofa/helper/BackTrace.h>
#include <SofaSimulationGraph/DAGSimulation.h>
#include <ros2/flow/helper/PluginRepository.h>

#define QUOTE(x) Q(x)
#define Q(x) #x

namespace ros2::sofaplugin::qt {

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    ros2::flow::helper::PluginRepository::registerPlugin("ros2_sofa_qt");
}


//static int initGuiPlugin() {
//#ifdef SOFA_BUILD_DIR
//    std::string sofa_path = std::filesystem::canonical(QUOTE(SOFA_BUILD_DIR));

//    // Add resources dir to GuiDataRepository
//    const std::string runSofaIniFilePath = sofa_path + std::string("/etc/runSofa.ini");
//    std::cout << "INIT SOFA PATH : "  << runSofaIniFilePath << std::endl;

//    std::map<std::string, std::string> iniFileValues = sofa::helper::Utils::readBasicIniFile(runSofaIniFilePath);
//    if (iniFileValues.find("RESOURCES_DIR") != iniFileValues.end())
//    {
//        std::string dir = iniFileValues["RESOURCES_DIR"];
//        dir = sofa::helper::system::SetDirectory::GetRelativeFromProcess(dir.c_str());
//        if(sofa::helper::system::FileSystem::isDirectory(dir))
//        {
//            sofa::gui::GuiDataRepository.addFirstPath(dir);
//        }
//    }
//#endif




//    sofa::gui::initSofaGui();
//    sofa::gui::GUIManager::Init("runSofa","qglviewer");

//    return 0;
//}

//int initPlugin = initGuiPlugin();

}

