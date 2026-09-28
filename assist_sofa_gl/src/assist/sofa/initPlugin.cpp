#include <sofa/gl/DrawToolGL.h>
#include <assist/gl/visual/VisualModel.h>
#include <assist/gl/GLContext.h>

#include <sofa/core/ExecParams.h>
#include <sofa/simulation/VisualVisitor.h>
#include <sofa/core/visual/VisualParams.h>
#include <sofa/simulation/UpdateBoundingBoxVisitor.h>
#include <sofa/core/visual/VisualLoop.h>
#include <GL/gl.h>
#include <sofa/simulation/UpdateContextVisitor.h>
#include <sofa/core/visual/VisualManager.h>
#include <assist/gl/camera/BaseCamera.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/gl/visual/VisualModel.h>
#include <assist/gl/GLContext.h>
#include <sofa/simulation/RequiredPlugin.h>
#include <assist/sofa/gl/SofaDisplayFlag.h>
#include <sofa/core/ObjectFactory.h>

namespace assist::sofaplugin {

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {

    // SOFA's GL tool destroys GPU resources in its destructor. Plugin/static
    // teardown may run after the last GLFW context is gone (or in assist_main,
    // which never creates one), so keep this process-wide tool alive until exit.
    static auto * m_drawTools = new sofa::gl::DrawToolGL();
    sofa::core::visual::VisualParams * vparams = sofa::core::visual::VisualParams::defaultInstance();

    vparams->drawTool() = m_drawTools;
    vparams->setSupported(sofa::core::visual::API_OpenGL);

    auto plugin = sofa::core::objectmodel::New<sofa::simulation::RequiredPlugin>();
    plugin->setName("assist_sofa_gl");
    plugin->d_pluginName.beginEdit()->push_back(std::string("Sofa.GL.Component.Rendering3D"));
    plugin->d_pluginName.endEdit();
    plugin->loadPlugin();
//    sofa::core::ObjectFactory::getInstance()->registerObjectsFromPlugin("Sofa.GL.Component.Rendering3D");
}

}
