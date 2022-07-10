#include <ros2/flow/ObjectFactory.h>
#include <ros2/flow/helper/PluginRepository.h>

#define QUOTE(x) Q(x)
#define Q(x) #x

namespace ros2::sofaplugin::gl {

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    ros2::flow::helper::PluginRepository::registerPlugin("ros2_sofa_gl");
}

}

