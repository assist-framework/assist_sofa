#include <assist/sofaplugin/SofaExternalViewer.h>

#include <utility>

namespace assist::sofaplugin {
namespace {

SofaExternalViewer::Launcher& registeredLauncher()
{
    static SofaExternalViewer::Launcher launcher;
    return launcher;
}

} // namespace

void SofaExternalViewer::setLauncher(Launcher launcher)
{
    registeredLauncher() = std::move(launcher);
}

bool SofaExternalViewer::open(SofaRoot* root)
{
    auto& launcher = registeredLauncher();
    return root && launcher && launcher(root);
}

} // namespace assist::sofaplugin
