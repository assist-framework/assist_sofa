#include <assist/sofaplugin/SofaRoot.h>
#include <assist/core/ObjectFactory.h>
#include <assist/sofaplugin/SofaFactory.h>

namespace assist::sofaplugin {

int SofaRootClass = assist::core::RegisterObject()
.add_node<SofaRoot>(R"(* The `SofaRoot` component provides a bridge between the Assist framework
                 * and a SOFA simulation root node. It exposes access to the underlying
                 * SOFA scene, synchronizes names and state, and offers control utilities
                 * such as animation, stepping, and visitor execution. This component
                 * serves as the main entry point for integrating and managing SOFA
                 * simulations within an Assist graph.)");

}
