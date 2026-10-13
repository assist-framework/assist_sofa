#include <assist/ast/binding/AST_SofaRoot.h>
#include <assist/ast/binding/AST_AssistSofaObject.h>
#include <assist/ast/binding/AST_SofaParamsWrapper.h>
#include <assist/ast/AstElement.h>
#include <assist/ast/AstFactory.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <assist/ast/AstParser.h>
#include <sofa/simulation/RequiredPlugin.h>
#include <sofa/simulation/common/SceneLoaderXML.h>

namespace assist::ast {

class SofaParser : public ast::AstParser {
public:

    static const char * parser_name() { return "sofa"; }

    static const char * parser_ext() { return ".scn"; }

    const char * getName() const override { return parser_name(); }

    static void copy_node(sofa::simulation::Node * src,sofa::simulation::Node * dst) {
        for (auto p : src->getDataFields()) {
            auto dst_data = dst->findData(p->getName());
            if (dst_data) dst_data->read(p->getValueString());
        }

        const auto objects = src->object;
        for (const auto& obj : objects)
        {
            src->removeObject(obj);
            dst->addObject(obj);
        }

        for (auto n : src->child) {
            auto new_node = sofa::core::objectmodel::New<sofa::simulation::Node>();
            new_node->setName(n->getName());
            dst->addChild(new_node);
            copy_node(n.get(),new_node.get());
        }
    }

    bool read(std::istream& in,ast::AstElement * elmt) override {
        auto ast_root = elmt->as<ast::AstRootElement>();
        if (!ast_root) return false;

        std::ostringstream oss;
        oss << in.rdbuf();

        std::string scene(assist::core::helper::FileRepository::getScenePath());
        sofa::helper::system::DataRepository.addLastPath(assist::core::helper::FileRepository::getParentDirectory(scene));
        sofa::simulation::graph::init();

        auto plugin = sofa::core::objectmodel::New<sofa::simulation::RequiredPlugin>();
        plugin->setName("Assist.Sofa");

        auto* plugins = plugin->d_pluginName.beginEdit();

        plugins->push_back("Sofa.Component.Visual");

        plugins->push_back("Sofa.Component.AnimationLoop");

        plugins->push_back("Sofa.Component.Constraint.Lagrangian.Solver");
        plugins->push_back("Sofa.Component.Constraint.Lagrangian.Correction");

        plugins->push_back("Sofa.Component.Collision.Detection.Algorithm");
        plugins->push_back("Sofa.Component.Collision.Detection.Intersection");
        plugins->push_back("Sofa.Component.Collision.Geometry");
        plugins->push_back("Sofa.Component.Collision.Response.Contact");

        plugins->push_back("Sofa.Component.IO.Mesh");

        plugins->push_back("Sofa.Component.Topology.Container.Grid");
        plugins->push_back("Sofa.Component.Topology.Container.Constant");

        plugins->push_back("Sofa.Component.IntegrationScheme.Backward");

        plugins->push_back("Sofa.Component.LinearSolver.Iterative");
        plugins->push_back("Sofa.Component.LinearSystem");

        plugins->push_back("Sofa.Component.StateContainer");
        plugins->push_back("Sofa.Component.Mass");

        plugins->push_back("Sofa.Component.SolidMechanics.FEM.Elastic");

        plugins->push_back("Sofa.Component.Mapping.Linear");

        plugins->push_back("Sofa.GL.Component.Shader");
        plugins->push_back("Sofa.GL.Component.Rendering3D");
        plugin->d_pluginName.endEdit();

        plugin->loadPlugin();

        sofaplugin::SofaRoot::SPtr sofa_root(new sofaplugin::SofaRoot());
        sofa::simulation::Node::SPtr root = sofa::simulation::SceneLoaderXML::loadFromMemory(scene.c_str(), oss.str().c_str());

        if (root == NULL)
        {
            std::cout << "Error loadling sofa file : " << scene << std::endl;
            return false;
        }

        copy_node(root.get(), sofa_root->getSofaObject());

        core::RootContext::getRootContext()->moveNode(sofa_root);

        return true;
    }

    bool write(std::ostream& ,const AstElement * ,unsigned = 0) override {
        return false;
    }


};


int SofaregisteryParser = ast::AstParserRegistry::registerParser<SofaParser>();



AstConnectionPath compute_path_from_sofa_root(sofaplugin::SofaRoot * sofa) {
    return {sofa->getName(),""};
}

AstConnectionPath compute_path_from_assist_sofa_node(sofaplugin::AssistSofaNode * sofa) {
    auto * root = sofaplugin::toAssistNode(dynamic_cast<sofa::simulation::Node *>(sofa->getSofaObject()->getContext()->getRootContext()));
    return root ? AstConnectionPath{root->getName(),sofa->getSofaObject()->getPathName()}
                : AstConnectionPath{"",sofa->getSofaObject()->getPathName()};
}

AstConnectionPath compute_path_from_sofa_node_wrapper(sofaplugin::AssistSofaNodeWrapper * sofa) {
    auto assist_root = sofaplugin::toAssistNode(dynamic_cast<sofa::simulation::Node *>(sofa->getSofaObject()->getContext()->getRootContext()));
    if (!assist_root) return {"",sofa->getSofaObject()->getPathName()};
    return {assist_root->getName(), sofa->getSofaObject()->getPathName()};
}

AstConnectionPath compute_path_from_sofa_object(sofaplugin::AssistSofaObjectWrapper * sofa) {
    auto assist_root = sofaplugin::toAssistNode(dynamic_cast<sofa::simulation::Node *>(sofa->getSofa()->getContext()->getRootContext()));
    if (!assist_root) return {"", sofa->getSofa()->getPathName()};
    return {assist_root->getName(),sofa->getSofa()->getPathName()};

}

AstConnectionPath compute_path_from_sofa_data(sofaplugin::AssistSofaParamsWrapper * sofa) {
    auto owner = dynamic_cast<sofa::core::objectmodel::BaseComponent *>(sofa->getData()->getOwner());
    auto assist_root = sofaplugin::toAssistNode(dynamic_cast<sofa::simulation::Node *>(owner->getContext()->getRootContext()));
    if (!assist_root) return {"",sofa->getData()->getPathName()};
    else return {assist_root->getName(), sofa->getData()->getPathName()};
}

// static core::BaseConnectable * getConnectableFromeAssistSofa(sofaplugin::AssistSofaObjectWrapper * obj,const std::string name) {
//     for (auto c : obj->getConnectable()) {
//         if (c->getName() == name) return c;
//     }
//     return NULL;
// }

// static core::BaseConnectable * getConnectableInSofaNode(sofa::simulation::Node * root,const std::string & path) {
//     std::cout << "sldkfjsldkfjsldkfsdfsdfsfj" << path << std::endl;


//     std::string p = path;
//     while (!p.empty() && (p[0] == '/' || p[0] == '.'))
//         p.erase(p.begin());

//     // --- découpe premier token ---
//     size_t pos = std::min(
//         p.find('.') == std::string::npos ? p.size() : p.find('.'),
//         p.find('/') == std::string::npos ? p.size() : p.find('/')
//     );

//     std::string token = (pos == p.size()) ? p : p.substr(0, pos);
//     std::string rest  = (pos == p.size()) ? "" : p.substr(pos + 1);

//     std::cout << "search " << path << std::endl;

//     // --- cas terminal : champ local ---
//     if (rest.empty()) {
//         auto assist_node = sofaplugin::toAssistNode(root);

//         std::cout << "search " << token << " in  " << assist_node->getName() << std::endl;
//         for (auto c : assist_node->getConnectable()) {
//             if (c->getName() == token)
//                 return c;
//         }

//         std::cerr << "[ASTLoader]" << assist_node->getName() << " has no attribute " << token << std::endl;
// //         for (auto it=root->getParams().cbegin();it!=root->getParams().cend();it++) if ((*it)->getName() == token) return *it;
// //         for (auto it=root->getLinks().cbegin();it!=root->getLinks().cend();it++) if ((*it)->getName() == token) return *it;
// //         for (auto it=root->getDataOuts().cbegin();it!=root->getDataOuts().cend();it++) if ((*it)->getName() == token) return *it;
//     } else {
//         // --- recherche objet ---
//         auto& obj = root->object;
//         for (unsigned i = 0; i < obj.size(); i++) {
//             if (!obj[i]) continue;
//             if (obj[i]->getClassName() == "RequiredPlugin") continue;

//             if (obj[i]->getName() == token) {
//                 auto object = sofaplugin::toAssistObject(obj[i]);
//                 if (! object) return NULL;
//                 return getConnectableFromeAssistSofa(object,rest);
//             }
//         }

//         // --- recherche node enfant ---
//         auto& child = root->child;
//         for (unsigned i = 0; i < child.size(); i++) {
//             auto childNode = child[i].get();
//             if (!childNode) continue;

//             if (childNode->getName() == token) {
//                 return AstGetConnectableFactory::invoke(childNode,rest);
//             }
//         }
//     }

//     return NULL;
// }

// static core::BaseConnectable * getConnectableInSofaRoot(sofaplugin::SofaRoot * root,const std::string & path) {
//     std::cout << "sldkfjsldkfjsldkfj" << path << std::endl;
//     return getConnectableInSofaNode(root->getSofaObject(),path);
// }

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    AstGetConnectablePathFactory::add<sofaplugin::SofaRoot>(&compute_path_from_sofa_root);
    AstGetConnectablePathFactory::add<sofaplugin::AssistSofaParamsWrapper>(&compute_path_from_sofa_data);
    AstGetConnectablePathFactory::add<sofaplugin::AssistSofaObjectWrapper>(&compute_path_from_sofa_object);
    AstGetConnectablePathFactory::add<sofaplugin::AssistSofaNodeWrapper>(&compute_path_from_sofa_node_wrapper);
    AstGetConnectablePathFactory::add<sofaplugin::AssistSofaNode>(&compute_path_from_assist_sofa_node);

    // AstGetConnectableFactory::add<sofaplugin::SofaRoot>(&getConnectableInSofaRoot);
    // AstGetConnectableFactory::add<sofa::simulation::Node>(&getConnectableInSofaNode);
}


}
