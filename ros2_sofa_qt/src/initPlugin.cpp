#include <QSurface>>


namespace ros2::python::qt {


static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    QSurfaceFormat format;
    format.setSwapInterval(0);
    QSurfaceFormat::setDefaultFormat(format);
}

}
