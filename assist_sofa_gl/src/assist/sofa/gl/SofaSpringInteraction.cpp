#include <assist/sofa/gl/SofaSpringInteraction.h>
#include <assist/gl/interaction/InteractionFactory.h>

namespace assist::sofaplugin {

int SofaSpringInteractionClass = gl::InteractionFactory::RegisterClass()
.add<SofaSpringInteraction>()
.add<SofaSpringAttachmentInteraction>()
.add<SofaFixedPointInteraction>();

}
