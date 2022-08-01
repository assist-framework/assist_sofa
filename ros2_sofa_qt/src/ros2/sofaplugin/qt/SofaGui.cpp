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

sofa::helper::SofaViewerCreator<myQtGLViewer> myQtGLViewer_class("myqglviewer",false);

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    QSurfaceFormat format;
    format.setSwapInterval(0);
    QSurfaceFormat::setDefaultFormat(format);
}


}

