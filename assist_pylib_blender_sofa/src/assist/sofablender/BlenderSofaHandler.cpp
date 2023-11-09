#include <assist/core/ObjectFactory.h>
#include <assist/sofablender/BlenderSofaHandler.h>
#include <assist/pylib/BlenderBackend.h>

namespace assist::blender {

int BlenderHandlerSofaClass = BlenderBackend::register_handler<BlenderSofaHandler>();

}
