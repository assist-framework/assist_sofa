#include <assist/sofa/SofaWrapperGui.h>
#include <assist/sofa/SofaRootNodeGui.h>

namespace assist::visual {

void SocketSofa_In::notify_connected(BaseSocket* s) {
    is_forced_visible = ! dynamic_cast<SocketSofa_Out*>(s);
}

void SocketSofa_Out::notify_connected(BaseSocket* s) {
    is_forced_visible = ! dynamic_cast<SocketSofa_In*>(s);
}


// void SofaWrapperGui::force_visible(NodePinGui* pin) {
    // auto owner = m_owner->getData()->getOwner()->toBaseObject();
    // if (! owner) {
    //     std::cout << "no owner" << std::endl;
    //     is_forced_visible = true;
    //     return;
    // }

    // auto sofa_root = dynamic_cast<sofaplugin::SofaRoot*>(owner->getContext()->getRootContext());
    // if (! sofa_root) {
    //     std::cout << "no root" << std::endl;
    //     is_forced_visible = true;
    //     return;
    // }

    // auto gui = sofa_root->internalData().get<BaseNodeGui,SofaRootNodeGui>();
    // if (! gui)  {
    //     is_forced_visible = true;
    //     std::cout << "no gui" << std::endl;
    //     return;
    // }

    // is_forced_visible = gui->d_force_sofa_pins.getValue();
//     if (! dynamic_cast<SofaWrapperGui*>(pin))
//         is_forced_visible = true;
// }

}


