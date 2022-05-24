#include <ros2/sofaplugin/qt/SofaGui.h>
#include <ros2/flow/ObjectFactory.h>
#include <filesystem>
#include <sofa/helper/Utils.h>
#include <sofa/helper/system/FileSystem.h>
#include <sofa/gui/GuiDataRepository.h>

//#define QUOTE(x) Q(x)
//#define Q(x) #x

namespace ros2::sofaplugin {

int SofaGuiClass = flow::RegisterObject("SofaGUI")
.add<SofaGui>();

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

