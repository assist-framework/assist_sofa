#include <sofa/core/ObjectFactory.h>
#include <sofa/core/objectmodel/BaseObject.h>
#include <sofa/core/objectmodel/KeypressedEvent.h>
#include <sofa/core/visual/VisualParams.h>
#include <sofa/defaulttype/RigidTypes.h>
#include <sofa/type/vector.h>

namespace assist::sofaplugin {

// Small, transport-independent SOFA scene controls owned by ASSIST. They
// carry no ROS context, message type, socket, scheduler or mechanical state.
class AssistBoolToggle final : public sofa::core::objectmodel::BaseObject {
public:
    SOFA_CLASS(AssistBoolToggle, sofa::core::objectmodel::BaseObject);
    sofa::core::objectmodel::Data<bool> d_value;
    sofa::core::objectmodel::Data<std::string> d_keys;

    AssistBoolToggle()
        : d_value(initData(&d_value, false, "value", "Boolean value toggled by the configured keys"))
        , d_keys(initData(&d_keys, std::string("pP"), "keys", "Keys that toggle the boolean"))
    { f_listening.setValue(true); }

    void handleEvent(sofa::core::objectmodel::Event* event) override {
        if (const auto* key = dynamic_cast<sofa::core::objectmodel::KeypressedEvent*>(event))
            if (d_keys.getValue().find(key->getKey()) != std::string::npos)
                d_value.setValue(!d_value.getValue());
    }
};

class AssistPoseDisplay final : public sofa::core::objectmodel::BaseObject {
public:
    SOFA_CLASS(AssistPoseDisplay, sofa::core::objectmodel::BaseObject);
    using Rigid = sofa::defaulttype::Rigid3dTypes::Coord;
    sofa::core::objectmodel::Data<sofa::type::vector<Rigid>> d_poses;
    sofa::core::objectmodel::Data<double> d_scale;

    AssistPoseDisplay()
        : d_poses(initData(&d_poses, "poses", "Rigid poses displayed as coordinate frames"))
        , d_scale(initData(&d_scale, 0.1, "scale", "Coordinate-frame axis length"))
    {}

    void draw(const sofa::core::visual::VisualParams* params) override {
        if (d_scale.getValue() <= 0.) return;
        for (const auto& pose : d_poses.getValue())
            params->drawTool()->drawFrame(pose.getCenter(), pose.getOrientation(),
                sofa::type::Vec3d(d_scale.getValue(),d_scale.getValue(),d_scale.getValue()));
    }
};

namespace {
[[maybe_unused]] const bool registered = [] {
    sofa::core::ObjectRegistrationData toggle("Transport-independent boolean keyboard control owned by ASSIST");
    toggle.add<AssistBoolToggle>();
    sofa::core::ObjectFactory::getInstance()->registerObjects(toggle);
    sofa::core::ObjectRegistrationData display("Transport-independent rigid pose display owned by ASSIST");
    display.add<AssistPoseDisplay>();
    sofa::core::ObjectFactory::getInstance()->registerObjects(display);
    return true;
}();
}
} // namespace assist::sofaplugin
