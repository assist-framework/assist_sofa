#pragma once

#include <functional>

namespace assist::sofaplugin {

class SofaRoot;

// Kept in assist_sofa so graph editors can request the optional native viewer
// without depending on GLFW/SofaImGui.  The GUI plugin registers the launcher
// when it is loaded.
class SofaExternalViewer {
public:
    using Launcher = std::function<bool(SofaRoot*)>;

    static void setLauncher(Launcher launcher);
    static bool open(SofaRoot* root);
};

} // namespace assist::sofaplugin
