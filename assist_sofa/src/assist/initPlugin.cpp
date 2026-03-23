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

#include <sofa/helper/AdvancedTimer.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/sofaplugin/SofaFactory.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <sofa/helper/system/PluginManager.h>
#include <sofa/simulation/RequiredPlugin.h>

#define QUOTE(x) Q(x)
#define Q(x) #x

namespace sofa::helper {

extern void setCurRecords(type::vector<Record>* ptr);

}

namespace sofa::simulation {

extern void registerDefaultVisualManagerLoop(sofa::core::ObjectFactory* factory);
extern void registerDefaultAnimationLoop(sofa::core::ObjectFactory* factory);

}

namespace assist::sofaplugin {

static sofa::type::vector<sofa::helper::Record> s_sofa_records;
static std::set<std::string> s_sofa_timer_name;
static std::thread::id sofa_id = std::thread::id();

static void insert_in_records(std::vector<assist::core::helper::AdvancedTimer::Record> & records,const assist::core::helper::AdvancedTimer::Time_t & start,
                             assist::core::helper::AdvancedTimer::RecordType type, const std::string & name, long time_sofa,unsigned level,double d) {

    long start_value_us = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::time_point_cast<std::chrono::microseconds>(start).time_since_epoch()).count();
    long ell = time_sofa - start_value_us;

    int i = records.size();
    records.resize(i+1);

    while (i>=1) {
        long value_us = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::time_point_cast<std::chrono::microseconds>(records[i].start_time).time_since_epoch()).count();
        if (value_us<ell) break;
        records[i] = records[i-1];
        i--;
    }

    auto it = s_sofa_timer_name.find(name);
    if (it == s_sofa_timer_name.cend()) {
        s_sofa_timer_name.insert(name);
        it = s_sofa_timer_name.find(name);
    }

    records[i].label = (*it).c_str();
    records[i].type = type;
    records[i].level = level;
    records[i].valid = (type == assist::core::helper::AdvancedTimer::TIMER) ? false : true;
    records[i].data = d;
    records[i].start_time = start + std::chrono::microseconds(ell);
    records[i].end_time = records[i].start_time;
}

static void close_begin_in_records(std::vector<assist::core::helper::AdvancedTimer::Record> & records,const assist::core::helper::AdvancedTimer::Time_t & start,
                                  const std::string & name, long time_sofa) {

    int i = records.size()-1;
    while (i>=0) {
        if (records[i].label == name &&
            records[i].type == assist::core::helper::AdvancedTimer::TIMER &&
            records[i].valid == false) {

            long start_value_us = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::time_point_cast<std::chrono::microseconds>(start).time_since_epoch()).count();
            long ell = time_sofa - start_value_us;

            records[i].end_time = start + std::chrono::microseconds(ell);
            records[i].valid = true;
            return;
        }
        i--;
    }
}

static void insert_in_records(std::vector<assist::core::helper::AdvancedTimer::Record> & records_data,const assist::core::helper::AdvancedTimer::Time_t & start) {
    unsigned level = 0;
    for (unsigned i=0;i<s_sofa_records.size();i++) {
        std::string name = sofa::helper::AdvancedTimer::Id<sofa::helper::AdvancedTimer::Step>::IdFactory::getName(s_sofa_records[i].id);

        if (s_sofa_records[i].type == sofa::helper::Record::RSTEP_BEGIN) {
            insert_in_records(records_data,start,assist::core::helper::AdvancedTimer::TIMER,
                             name,s_sofa_records[i].time,level,0.0);
            level++;
        } else if (s_sofa_records[i].type == sofa::helper::Record::RSTEP_END) {
            close_begin_in_records(records_data,start,name,s_sofa_records[i].time);
            level--;
        } else if (s_sofa_records[i].type == sofa::helper::Record::RVAL_SET) {
            insert_in_records(records_data,start,assist::core::helper::AdvancedTimer::VALSET,
                             name,s_sofa_records[i].time,level,s_sofa_records[i].val);
        }
    }
}

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
//#ifdef SOFA_PLUGIN_DIR
    std::string plugin_path = QUOTE(SOFA_PLUGIN_DIR);
    if (!plugin_path.empty()) {
        auto lib_path = std::filesystem::canonical(plugin_path+"/..");
        std::cout << "PLUGIN DIR IS = " << lib_path << std::endl;
        sofa::helper::system::PluginRepository.addFirstPath(lib_path);
    }
//#endif

//    sofa::helper::system::PluginRepository.addFirstPath(core::helper::PluginRepository::getPluginDirPath());

#ifdef SOFA_SOURCE_DIR
    std::string source_dir = QUOTE(SOFA_SOURCE_DIR);
    std::cout << "SOFA SOURCE DIR IS = " << source_dir << std::endl;
    if (!source_dir.empty()) {
        sofa::helper::system::DataRepository.addLastPath(std::filesystem::canonical(source_dir));
        sofa::helper::system::DataRepository.addLastPath(std::filesystem::canonical(source_dir+"/share/"));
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

    assist::core::helper::AdvancedTimer::TimerRecord & records = assist::core::helper::AdvancedTimer::getRecords(sofa_id);
    records.setName("Sofa");

    core::helper::Scheduler::addScheduler(&s_sofa_records, "SofaTimer", [](){
        if (! assist::core::helper::AdvancedTimer::isActivatedTimer()) return;

        assist::core::helper::AdvancedTimer::TimerRecord & records = assist::core::helper::AdvancedTimer::getRecords(sofa_id);
        if (! records.isActivated()) {
            s_sofa_records.clear();
            sofa::helper::setCurRecords(NULL);
            return;
        } else sofa::helper::setCurRecords(&s_sofa_records);

        std::vector<assist::core::helper::AdvancedTimer::Record> & records_data = records.getRecords(records.getIdWork());
        const assist::core::helper::AdvancedTimer::Time_t & start = records.getStartPeriod(records.getIdWork());

        insert_in_records(records_data,start);

        s_sofa_records.clear();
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

    auto plugin = sofa::core::objectmodel::New<sofa::simulation::RequiredPlugin>();
    plugin->setName("assist_sofa_Sofa.Component");
    plugin->d_pluginName.beginEdit()->push_back(std::string("Sofa.Component"));
    plugin->d_pluginName.endEdit();
    plugin->loadPlugin();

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
}

}

