#include <assist/sofa/SofaWrapperGui.h>
#include <assist/sofa/SofaRootNodeGui.h>

namespace assist::visual {

void SocketSofa_In::notify_connected(BaseSocket* s) {
    is_forced_visible = ! dynamic_cast<SocketSofa_Out*>(s);
}

void SocketSofa_Out::notify_connected(BaseSocket* s) {
    is_forced_visible = ! dynamic_cast<SocketSofa_In*>(s);
}


}


