#include <assist/visual/NodeGuiFactory.h>
#include <assist/visual/PinFactory.h>
#include <assist/sofa/SofaRootNodeGui.h>
#include <assist/sofaplugin/AssistSofaContext.h>
#include <assist/sofa/AssistSofaContextGui.h>

namespace assist::visual {

// static int sofaPins = PinFactory::Register()
// .add<sofaplugin::SofaParamsWrapper, SofaWrapperGui>(false)
// ;

    static BaseNodeGui * create_sofa_root(sofaplugin::SofaRoot * root) {
        return new SofaRootNodeGui(root);
//        BaseNodeGui::SPtr gui = root->internalData().get<BaseNodeGui>();
//        if (gui) return gui.get();

//        BaseNodeGui::SPtr res();
//        root->internalData().set<BaseNodeGui>(res);
//        return res.get();
    }

    static NodePinGui * create_sofa_wrapper(sofaplugin::AssistSofaParamsWrapper * sofa) {
        auto res = new SofaWrapperGui(sofa);
        res->setVisible(false);
        return res;
    }

    static BaseNodeGui * create_sofa_context(sofaplugin::AssistSofaContext * root) {
        return new AssistSofaContextGui(root);
//        BaseNodeGui::SPtr gui = root->internalData().get<BaseNodeGui>();
//        if (gui) return gui.get();

//        BaseNodeGui::SPtr res();
//        root->internalData().set<BaseNodeGui>(res);
//        return res.get();
    }

    static BaseNodeGui * create_sofa_internal_context(sofaplugin::AssistSofaContext::InternalSofaContext * root) {
        auto res = new SofaNodeRefGui(root,root);
        res->p_detached.setValue(true);
        return res;
    }


    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        NodeGuiFactory::add<sofaplugin::AssistSofaContext>(&create_sofa_context);        
        NodeGuiFactory::add<sofaplugin::AssistSofaContext::InternalSofaContext>(&create_sofa_internal_context);

        NodeGuiFactory::add<sofaplugin::SofaRoot>(&create_sofa_root);
        PinFactory::add<sofaplugin::AssistSofaParamsWrapper>(&create_sofa_wrapper);
    }

}

