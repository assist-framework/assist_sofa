#include <assist/sofa/SofaWrapperGui.h>
#include <assist/sofa/SofaRootNodeGui.h>

namespace assist::visual {

void SocketSofa_In::notify_connected(BaseSocket* s) {
    if (!dynamic_cast<SocketSofa_Out*>(s)) forceVisibleForCurrentFrame();
}

void SocketSofa_Out::notify_connected(BaseSocket* s) {
    if (!dynamic_cast<SocketSofa_In*>(s)) forceVisibleForCurrentFrame();
}


}

