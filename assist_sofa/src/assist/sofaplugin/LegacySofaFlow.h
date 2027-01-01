#pragma once

#include <memory>
#include <string>

#include <assist/core/model/nodes/SimpleTaskNode.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/model/links/Params.h>
#include <assist/core/model/tasks/TaskInputs.h>
#include <assist/core/type/FileName.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/core/type/Vec.h>
#include <assist/image/data/ProjectionTypes.h>
#include <assist/sofaplugin/SofaRoot.h>

#include <sofa/core/objectmodel/BaseData.h>
#include <sofa/simulation/Node.h>

namespace assist::sofaplugin {

class DataSofaSimulation {
public:
    DataSofaSimulation() = default;
    explicit DataSofaSimulation(sofa::simulation::Node::SPtr root)
        : m_root(std::move(root)) {}

    const sofa::simulation::Node::SPtr& getRoot() const { return m_root; }
    void setRoot(sofa::simulation::Node::SPtr root) { m_root = std::move(root); }

    friend std::istream& operator>>(std::istream& in, DataSofaSimulation&) { return in; }
    friend std::ostream& operator<<(std::ostream& out, const DataSofaSimulation&) { return out; }

private:
    sofa::simulation::Node::SPtr m_root;
};

sofa::core::objectmodel::BaseData* findLegacySofaData(
    const DataSofaSimulation& simulation, const std::string& path);

// Type-erased links are required because archived From/ToSofaData components
// selected their concrete data type from the XML `type` field.  The peer still
// owns the strongly typed storage; these links only retain and validate it.
class AnyDataLinkIn final : public core::BaseDataLinkIn {
public:
    explicit AnyDataLinkIn(const core::BaseInitLink& init)
        : BaseDataLinkIn(init) {}
    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    ~AnyDataLinkIn() override { disconnect(m_link); destroySentinelle(); }

    core::BaseDataSignal* getLinked() const override { return m_link; }
    const std::type_info& getDataTypeInfo() const override { return typeid(AnyDataLinkIn); }

    bool canConnect(core::BaseDataSignal* target, std::stringstream* error = nullptr) const override
    {
        if (!target) {
            if (error) *error << "Connection failed: source signal pointer is null.";
            return false;
        }
        return can_validate_input_path(target, error);
    }

    void connect(core::BaseDataSignal* target) override
    {
        if (!canConnect(target)) return;
        if (m_link) disconnect(m_link);
        validate_input_path(target);
        m_link = target;
        m_link->add_delete_callback(this, [this] { disconnect(m_link); });
        signal_connection.notify_event(this, m_link);
    }

    void disconnect(core::BaseDataSignal* target) override
    {
        if (!target || target != m_link) return;
        target->del_delete_callback(this);
        m_link = nullptr;
        signal_disconnection.notify_event(this, target);
    }

private:
    core::BaseDataSignal* m_link = nullptr;
};

class AnyDataLinkOut final : public core::BaseDataLinkOut {
public:
    explicit AnyDataLinkOut(const core::BaseInitLink& init)
        : BaseDataLinkOut(init) {}
    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    ~AnyDataLinkOut() override { disconnect(m_link); destroySentinelle(); }

    core::BaseDataSignal* getLinked() const override { return m_link; }
    const std::type_info& getDataTypeInfo() const override { return typeid(AnyDataLinkOut); }

    bool canConnect(core::BaseDataSignal* target, std::stringstream* error = nullptr) const override
    {
        if (!target) {
            if (error) *error << "Connection failed: target signal pointer is null.";
            return false;
        }
        return can_validate_output_path(target, error);
    }

    void connect(core::BaseDataSignal* target) override
    {
        if (!canConnect(target)) return;
        if (m_link) disconnect(m_link);
        validate_output_path(target);
        m_link = target;
        m_link->add_delete_callback(this, [this] { disconnect(m_link); });
        signal_connection.notify_event(this, m_link);
    }

    void disconnect(core::BaseDataSignal* target) override
    {
        if (!target || target != m_link) return;
        target->del_delete_callback(this);
        m_link = nullptr;
        signal_disconnection.notify_event(this, target);
    }

private:
    core::BaseDataSignal* m_link = nullptr;
};

class SofaSimulationLoader final : public core::SimpleTaskNode {
public:
    core::Params<core::Filename> p_filename;
    core::Params<bool> p_reload;
    core::DataOut<DataSofaSimulation> d_simulation;

    SofaSimulationLoader();
    ~SofaSimulationLoader() override;
    void init() override;

private:
    void load();
};

class SofaSimulationAnimate final : public core::SimpleTaskNode,
                                    public core::TaskInput_OnAnySignal {
public:
    core::DataLinkIn<DataSofaSimulation> l_simulation;
    core::DataOut<double> d_time;
    core::Params<bool> p_animate;

    SofaSimulationAnimate();
    void on_any_signal() override;
};

class FromSofaData final : public core::SimpleTaskNode,
                           public core::TaskInput_OnAnySignal {
public:
    core::DataLinkIn<DataSofaSimulation> l_simulation;
    core::Params<std::string> p_path;
    core::Params<std::string> p_type;
    AnyDataLinkOut l_data;

    FromSofaData();
    void init() override;
    void on_any_signal() override;

private:
    sofa::core::objectmodel::BaseData* findData() const;
    void update();
};

class ToSofaData final : public core::SimpleTaskNode,
                         public core::TaskInput_OnAnySignal {
public:
    core::DataLinkIn<DataSofaSimulation> l_simulation;
    core::Params<std::string> p_path;
    core::Params<std::string> p_type;
    AnyDataLinkIn l_data;

    ToSofaData();
    void init() override;
    void on_any_signal() override;

private:
    sofa::core::objectmodel::BaseData* findData() const;
    void update();
};

// Current typed replacements for archived dynamic SOFA/ROS bridge links.
// A concrete data signal lets the ROS transport select its conversion without
// relying on component construction order or a serialized standalone DataNode.
template<class T>
class TypedFromSofaData : public core::SimpleTaskNode,
                          public core::TaskInput_OnAnySignal {
public:
    core::DataLinkIn<DataSofaSimulation> l_simulation;
    core::Params<std::string> p_path;
    core::Params<std::string> p_type;
    core::DataOut<T> d_data;

    TypedFromSofaData()
        : core::TaskInput_OnAnySignal("scheduler", "Optional sampling signal")
        , l_simulation(_init("simulation", "Nested SOFA simulation"))
        , p_path(_init(std::string(), "path", "SOFA object data path"))
        , p_type(_init(std::string(), "type", "Archived SOFA/Assist conversion type"))
        , d_data(_init(T{}, "data", "Converted Assist output"))
    {}

    void init() override { update(); }
    void on_any_signal() override { update(); }

private:
    void update()
    {
        if (!l_simulation.isConnected()) return;
        auto* source = findLegacySofaData(l_simulation.getValue(), p_path.getValue());
        if (source) d_data.setValueString(source->getValueString());
    }
};

template<class T>
class TypedToSofaData : public core::SimpleTaskNode,
                        public core::TaskInput_OnAnySignal {
public:
    core::DataLinkIn<DataSofaSimulation> l_simulation;
    core::Params<std::string> p_path;
    core::Params<std::string> p_type;
    core::Params<std::string> p_initialValue;
    // The ROS subscriber owns an output conversion link and writes directly
    // into the connected signal. An in/out endpoint is both that signal and a
    // regular Assist input, independently of component construction order.
    core::DataLinkInOut<T> l_data;

    TypedToSofaData()
        : core::TaskInput_OnAnySignal("scheduler", "Optional transfer signal")
        , l_simulation(_init("simulation", "Nested SOFA simulation"))
        , p_path(_init(std::string(), "path", "SOFA object data path"))
        , p_type(_init(std::string(), "type", "Archived SOFA/Assist conversion type"))
        , p_initialValue(_init(std::string(), "initialValue", "Optional value used before an external producer updates the bridge"))
        , l_data(_init("data", "Assist input to transfer"))
    {
        p_initialValue.add_callback([this] {
            if (!p_initialValue.getValue().empty())
                l_data.setValueString(p_initialValue.getValue());
        });
    }

    void init() override { update(); }
    void on_any_signal() override { update(); }

private:
    void update()
    {
        if (!l_simulation.isConnected()) return;
        auto* target = findLegacySofaData(l_simulation.getValue(), p_path.getValue());
        if (target) target->read(l_data.getValueString());
    }
};

using Vec3Array = std::vector<assist::Vec3d>;
using DoubleArray = std::vector<double>;
using IntArray = std::vector<int>;
using Rigid3 = assist::Rigid3d;

class FromSofaBoolData final : public TypedFromSofaData<bool> {};
class FromSofaVec3Data final : public TypedFromSofaData<Vec3Array> {};
class FromSofaDoubleArrayData final : public TypedFromSofaData<DoubleArray> {};
class FromSofaIntArrayData final : public TypedFromSofaData<IntArray> {};
class FromSofaRigidData final : public TypedFromSofaData<Rigid3> {};
class FromSofaProjectionData final
    : public TypedFromSofaData<image::ProjectionMatrixData> {};

// Read SOFA data owned by an embedded SofaRoot.  A SOFA Data wrapper is not an
// Assist signal, so consumers such as network streamers need a typed bridge.
template<class T>
class TypedFromSofaRootData : public core::SimpleTaskNode,
                              public core::TaskInput_OnAnySignal {
public:
    core::DataLinkIn<SofaRoot::SofaRootAccessor> l_root;
    core::Params<std::string> p_path;
    core::DataOut<T> d_data;

    TypedFromSofaRootData()
        : core::TaskInput_OnAnySignal("signal", "Optional sampling signal")
        , l_root(_init("root", "Embedded SOFA scene"))
        , p_path(_init(std::string{}, "path", "SOFA object data path"))
        , d_data(_init(T{}, "data", "Converted Assist output")) {}

    void init() override { update(); }
    void on_any_signal() override { update(); }

private:
    void update() {
        if (!l_root.isConnected()) return;
        auto* root = l_root.getValue().getSofa();
        const auto& path = p_path.getValue();
        const auto separator = path.find_last_of('.');
        if (!root || separator == std::string::npos) return;
        auto* object = root->get<sofa::core::objectmodel::BaseObject>(path.substr(0, separator));
        auto* source = object ? object->findData(path.substr(separator + 1)) : nullptr;
        if (source) d_data.setValueString(source->getValueString());
    }
};

class FromSofaRootVec3Array final : public TypedFromSofaRootData<Vec3Array> {};
class FromSofaRootTriangles final : public TypedFromSofaRootData<std::vector<Vec3u>> {};
class FromSofaRootQuads final : public TypedFromSofaRootData<std::vector<Vec4u>> {};

class ToSofaBoolData final : public TypedToSofaData<bool> {};
class ToSofaVec3Data final : public TypedToSofaData<Vec3Array> {};
class ToSofaDoubleArrayData final : public TypedToSofaData<DoubleArray> {};
class ToSofaIntArrayData final : public TypedToSofaData<IntArray> {};
class ToSofaRigidData final : public TypedToSofaData<Rigid3> {};
class ToSofaProjectionData final
    : public TypedToSofaData<image::ProjectionMatrixData> {};

// Model-side half of the historical viewer.  Rendering remains optional and
// can be supplied by assist_sofa_gl; scene loading and data ownership stay in
// assist_sofa so headless projects do not acquire a GL dependency.
class SofaSimulationDrawer final : public core::SimpleTaskNode {
public:
    core::DataLinkIn<DataSofaSimulation> l_input;

    SofaSimulationDrawer()
        : l_input(_init("input", "SOFA simulation exposed to a visual backend")) {}

    bool isDataAvailable() const { return l_input.isConnected(); }
    const DataSofaSimulation* simulation() const
    {
        return l_input.isConnected() ? &l_input.getValue() : nullptr;
    }
};

} // namespace assist::sofaplugin
