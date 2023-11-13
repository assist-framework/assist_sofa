#include <assist/core/ObjectFactory.h>
#include <sofa/helper/system/SetDirectory.h>
#include <sofa/helper/system/FileSystem.h>
#include <sofa/simulation/graph/init.h>
#include <sofa/helper/system/FileRepository.h>
#include <filesystem>
#include <sofa/helper/BackTrace.h>
#include <sofa/simulation/graph/DAGSimulation.h>
#include <assist/core/helper/PluginRepository.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/helper/FileRepository.h>

#include <assist/sofaplugin/Timer.h>
#include <assist/sofaplugin/SofaFactory.h>

#define QUOTE(x) Q(x)
#define Q(x) #x

namespace sofa::helper {

//extern std::atomic<int> activeTimers;
extern void setCurRecords(type::vector<Record>* ptr);


}

namespace assist::sofaplugin {

static sofa::type::vector<sofa::helper::Record> assist_recoords;

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
#ifdef SOFA_PLUGIN_DIR
    std::string plugin_path = QUOTE(SOFA_PLUGIN_DIR);
    std::cout << "PLUGIN DIR IS = " << plugin_path << std::endl;
    if (!plugin_path.empty()) {
        auto lib_path = std::filesystem::canonical(plugin_path);
        sofa::helper::system::PluginRepository.addFirstPath(lib_path);
    }
#endif

    sofa::helper::system::PluginRepository.addFirstPath(core::helper::PluginRepository::getPluginDirPath());

#ifdef SOFA_SOURCE_DIR
    std::string source_dir = QUOTE(SOFA_SOURCE_DIR);
    std::cout << "SOURCE DIR IS = " << source_dir << std::endl;
    if (!source_dir.empty()) {
        auto src_path = std::filesystem::canonical(source_dir);
        sofa::helper::system::DataRepository.addLastPath(src_path);
    }
#endif

    sofa::simulation::graph::init();
//    sofa::component::initSofaBase();

//    sofa::helper::BackTrace::autodump();

    if (sofa::simulation::getSimulation() == NULL) {
        sofa::simulation::setSimulation(new sofa::simulation::graph::DAGSimulation());
    }


//    sofa::helper::curRecordsThread = NULL;
//    sofa::helper::setCurRecords(&assist_recoords);

//    core::helper::Scheduler::addScheduler(&assist_recoords, "SofaTimer", [](){
//       for (unsigned i=0;i<assist_recoords.size();i++) {
//           if (assist_recoords[i].type == sofa::helper::Record::RSTEP_BEGIN) {
//                std::string name = sofa::helper::AdvancedTimer::Id<sofa::helper::AdvancedTimer::Step>::IdFactory::getName(assist_recoords[i].id);

//                auto & time = assist_recoords[i].time;

//                assist::core::helper::AdvancedTimer::stepBeginAtTime(name,time);
//            } else if (assist_recoords[i].type == sofa::helper::Record::RSTEP_END) {
//               std::string name = sofa::helper::AdvancedTimer::Id<sofa::helper::AdvancedTimer::Step>::IdFactory::getName(assist_recoords[i].id);

//               auto & time = assist_recoords[i].time;

//               assist::core::helper::AdvancedTimer::stepEndAtTime(name,time);
//           }
//       }

//       assist_recoords.clear();
//    });
//    sofa::helper::AdvancedTimer::setTimerWrapper(new sofa::helper::AssistTimerWrapper);
//    auto cb = [](void *){
//        sofa::helper::AdvancedTimer::getRecords()
//        std::cout << "myCB" << std::endl;

//    };

//    auto old = sofa::helper::AdvancedTimer::setSyncCallBack(cb);


    if (!core::helper::FileRepository::getScenePath().empty()) {
        std::filesystem::path path(core::helper::FileRepository::getScenePath());
        sofa::helper::system::DataRepository.addLastPath(std::filesystem::canonical(path.parent_path()));
    }
//#ifdef PLUGIN_SCENE_DIR
//    auto src_path = std::filesystem::canonical(QUOTE(PLUGIN_SCENE_DIR));
//    sofa::helper::system::DataRepository.addLastPath(src_path);
//    ros::flow
//#endif

//    return 0;
}

}

