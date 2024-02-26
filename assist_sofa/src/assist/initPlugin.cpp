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

extern void setCurRecords(type::vector<Record>* ptr);

}

namespace assist::sofaplugin {

static sofa::type::vector<sofa::helper::Record> s_sofa_recoords;
static std::set<std::string> s_sofa_timer_name;

static void insert_in_recods(std::vector<assist::core::helper::AdvancedTimer::Record> & records,assist::core::helper::AdvancedTimer::Time_t & start,
                             assist::core::helper::AdvancedTimer::RecordType type, const std::string & name, long time) {
    long start_value_ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::time_point_cast<std::chrono::milliseconds>(start).time_since_epoch()).count();
    long ell = time - start_value_ms;

    int i = records.size();
    records.resize(i+1);

//    while (i>=1) {
//        long value_ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::time_point_cast<std::chrono::milliseconds>(records[i].start).time_since_epoch()).count();
//        if (value_ms<ell) break;
//        if (value_ms==ell && type == assist::core::helper::AdvancedTimer::RecordType::BEGIN) break;

//        records[i].label = records[i-1].label;
//        records[i].type = records[i-1].type;
//        records[i].start = records[i-1].start;
//        records[i].data = records[i-1].data;

//        i--;
//    }

    auto it = s_sofa_timer_name.find(name);
    if (it == s_sofa_timer_name.cend()) {
        s_sofa_timer_name.insert(name);
        it = s_sofa_timer_name.find(name);
    }

    records[i].label = (*it).c_str();
    records[i].type = type;
    records[i].start = start + std::chrono::milliseconds(ell);

//    std::cout << "INSERT IN " << i << std::endl;
}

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

    core::helper::Scheduler::addScheduler(&s_sofa_recoords, "SofaTimer", [](){
        if (! assist::core::helper::AdvancedTimer::isActivated()) {
            s_sofa_recoords.clear();
            sofa::helper::setCurRecords(NULL);
            return;
        } else sofa::helper::setCurRecords(&s_sofa_recoords);

        std::thread::id sofa_id;
        auto & records = assist::core::helper::AdvancedTimer::getRecords(sofa_id);

        std::vector<assist::core::helper::AdvancedTimer::Record> & records_data = records.records[records.idwork];
        assist::core::helper::AdvancedTimer::Time_t & start = records.start_period[records.idwork];

        for (unsigned i=0;i<s_sofa_recoords.size();i++) {
            std::string name = sofa::helper::AdvancedTimer::Id<sofa::helper::AdvancedTimer::Step>::IdFactory::getName(s_sofa_recoords[i].id);

            if (s_sofa_recoords[i].type == sofa::helper::Record::RSTEP_BEGIN) {
                insert_in_recods(records_data,start,assist::core::helper::AdvancedTimer::BEGIN,
                name,s_sofa_recoords[i].time * 0.001);
            } else if (s_sofa_recoords[i].type == sofa::helper::Record::RSTEP_END) {
                insert_in_recods(records_data,start,assist::core::helper::AdvancedTimer::END,
                name,s_sofa_recoords[i].time * 0.001);
            }
        }

        s_sofa_recoords.clear();
    });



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

