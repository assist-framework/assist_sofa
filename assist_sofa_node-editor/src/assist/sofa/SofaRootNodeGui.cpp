#include <assist/visual/NodeGuiFactory.h>
#include <assist/visual/PinFactory.h>
#include <assist/sofa/SofaRootNodeGui.h>

namespace assist::visual {

// static int sofaPins = PinFactory::Register()
// .add<sofaplugin::SofaParamsWrapper, SofaWrapperGui>(false)
// ;

    static BaseNodeGui * create_sofa_root(sofaplugin::SofaRoot * root) {
        BaseNodeGui::SPtr gui = root->internalData().get<BaseNodeGui>();
        if (gui) return gui.get();

        BaseNodeGui::SPtr res(new SofaRootNodeGui(root));
        root->internalData().set<BaseNodeGui>(res);
        return res.get();
    }

    static std::shared_ptr<NodePinGui> create_sofa_pin(sofaplugin::SofaParamsWrapper * root) {
        NodePinGui::SPtr gui = root->internalData().get<NodePinGui>();
        if (gui) return gui;

        NodePinGui::SPtr res(new SofaWrapperGui(root));
        root->internalData().set<NodePinGui>(res);
        return res;
    }


    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        NodeGuiFactory::add<sofaplugin::SofaRoot>(&create_sofa_root);
        PinFactory::add<sofaplugin::SofaParamsWrapper>(&create_sofa_pin);
    }

}

