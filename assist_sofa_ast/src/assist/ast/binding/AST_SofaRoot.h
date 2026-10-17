#pragma once

#include <assist/core/model/Base.h>
#include <assist/ast/AstFactory.h>
#include <assist/ast/AstPluginState.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <sofa/simulation/SceneCheckMainRegistry.h>
#include <assist/ast/binding/AST_SofaParamsWrapper.h>
#include <assist/ast/binding/AST_SofaNodeLoaded.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/AssistSofaNode.h>
#include <sofa/core/ObjectFactory.h>
#include <sofa/helper/system/SetDirectory.h>
#include <sofa/helper/system/Locale.h>
#include <sofa/helper/system/PluginManager.h>
#include <assist/sofaplugin/SofaRoot.h>
#include <assist/sofaplugin/AssistSofaContext.h>
#include <assist/ast/binding/AST_Container.h>
#include <assist/ast/binding/AST_BaseNode.h>
#include <assist/ast/binding/LegacyXmlPluginScan.h>
#include <assist/ast/AstParser.h>
#include <assist/core/helper/PluginRepository.h>
#include <cstdlib>
#include <filesystem>
#include <iomanip>
#include <fstream>
#include <iterator>
#include <regex>
#include <set>
#include <sstream>
#include <vector>

namespace assist::ast {

namespace AST_SofaRoot {

    inline thread_local std::vector<std::pair<sofa::core::objectmodel::BaseData *, std::string>> deferredBoolLinks;

    bool can_link_in_sofa(sofa::core::objectmodel::BaseContext* root, const std::string& key, const std::string& path) {
        if (key == "src") return true;

        std::string objectPath = path; // contient tout, y compris @
        std::string data;

        // Extraire un éventuel .data à la fin
        auto lastDot = path.find_last_of('.');
        if (lastDot != std::string::npos) {
            std::string maybeData = path.substr(lastDot + 1);
            std::string prefix = path.substr(0, lastDot);

            // On vérifie que le `.` est bien après le dernier `/`
            // (pour éviter de couper dans le path)
            auto lastSlash = path.find_last_of('/');
            if (lastSlash == std::string::npos || lastDot > lastSlash) {
                objectPath = prefix;
                data = maybeData;
            }
        }

        // Chercher l’objet avec le path complet (y compris @ et sous-paths)
        sofa::core::objectmodel::BaseObject* dest = nullptr;

        if (!root->findLinkDest(dest, objectPath.c_str(), nullptr)) {
            std::cerr << "ROOT PATH : " << root->getPathName() << std::endl;
            std::cerr << "NO OBJECT : " << objectPath << std::endl;
            return false;
        }

        // S’il y a un champ data à vérifier
        if (data.empty()) return false;

        if (dest->findData(data)) {
                std::cerr << "NO DATA : " << objectPath << " " <<  objectPath << std::endl;
            return true;
        }

        return false;
    }

    void load_tree(sofa::simulation::Node * root,AstNodeElement * parent);

    void load_sofa_object(sofa::simulation::Node * root,AstNodeElement * parent) {
        // Legacy mSofaPlugin is split into independently linked libraries.
        // Included XML does not necessarily carry its original RequiredPlugin.
        // Load the exact owning library before looking up these registered
        // SOFA objects. Never change the requested class or solver semantics.
        const std::string& className = parent->getClassName();
        const char* legacyProvider = nullptr;
        if (className == "CudaIncomingSparseMatrix" ||
            className == "CudaFullIncomingSparseMatrix" ||
            className == "MCudaSparseLDLSolver" ||
            className == "PrecondCPU" ||
            className == "PrecondGPU" ||
            className == "PrecondGPUND" ||
            className == "PrecondCusparse")
            legacyProvider = "mSofaCudaSolver";
        else if (className == "MTetrahedronFEMForceField")
            legacyProvider = "mSofaCudaForceField";
        else if (className == "MEulerImplicit" ||
                 className == "MSparseLDLSolver")
            legacyProvider = "mSofaSolver";

        if (legacyProvider && !AstPluginState::loadPlugin(legacyProvider))
            std::cerr << "[AST Sofa] Cannot load required legacy plugin "
                      << legacyProvider << " for " << className << std::endl;
        sofa::core::objectmodel::BaseObjectDescription desc_create;

        desc_create.setAttribute("type",parent->getClassName());

        auto attr_template = parent->getAttribute("template");
        if (attr_template) desc_create.setAttribute("template",attr_template->getValue());

        auto attr_namespace = parent->getAttribute("namespace");
        if (attr_namespace) desc_create.setAttribute("namespace",attr_namespace->getValue());

        std::vector<std::pair<std::string, std::string>> deferredNumericLinks;

//            std::vector<std::pair<std::string,std::string>> link_in_sofa;
//            std::vector<std::pair<std::string,std::string>> link_in_assist;

        for (auto attr : parent->getAttributes()) {
//                if ((*it)->get().size() && (*it)->get()[0] == BaseConnectionLoading::linkStr()[0]) {
//                    link_in_assist.push_back(std::pair<std::string,std::string>((*it)->Value(),(*it)->get()));
//                } else
            // Never forward "_field" into SOFA's object factory: it is
            // a deliberately disabled XML value, even when the field exists.
            if (attr.first.size() > 1 && attr.first.front() == '_') continue;
            // The removed legacy printLog2=0 option is logging-only, not
            // a solver parameter. Never pass it to SOFA factory parsing.
            if (attr.first == "printLog2" &&
                (attr.second->getValue() == "0" || attr.second->getValue() == "false") &&
                (parent->getClassName() == "InvSimuGenericConstraintSolver" ||
                 parent->getClassName() == "BlockGaussSeidelConstraintSolver"))
                continue;
            if (! attr.second->hasValue()) continue;

            // SOFA parses these numeric arrays before it resolves @Data links,
            // emitting spurious "replaced by 0" warnings. Resolve the parent
            // Data after factory construction, before scene initialization.
            const std::string & value = attr.second->getValue();
            if (!value.empty() && value.front() == '@' &&
                (attr.first == "indices" || attr.first == "points" ||
                 attr.first == "external_points" || attr.first == "auto")) {
                deferredNumericLinks.emplace_back(attr.first, value);
                continue;
            }

            //if we can find the link in sofa we immediately add it there
            // if (value.size() && value[0] == BaseConnectionLoading::linkStr()[0]) continue;
            // else
                desc_create.setAttribute(attr.first,attr.second->getValue());

//                 if ((*it)->get().size() && (*it)->get()[0] == '@') {
// //                    if (can_link_in_sofa(root,(*it)->Value(),(*it)->get())) {
//                         desc_create.setAttribute((*it)->Value(),(*it)->get());
//                         it = parent->delAttribute(it);
// //                        link_in_sofa.push_back(std::pair<std::string,std::string>((*it)->Value(),(*it)->get()));
// //                    }
//     //                else if (is_link_in_sofa(root->getRootContext(),(*it)->Value(),(*it)->get())) desc_create.setAttribute((*it)->Value(),(*it)->get());
// //                    else link_in_sofa.push_back(std::pair<std::string,std::string>((*it)->Value(),(*it)->get()));
//                 } else it++;
// //                else desc_create.setAttribute((*it)->Value(),(*it)->get());
        }

        //it's important to provide the @links in the desc in the factory since obj->parse in sofa does not work properly
        auto object = sofa::core::ObjectFactory::getInstance()->createObject(root,&desc_create);
        // Preview-only creation trace. The real SOFA factory (not CPP Parser
        // metadata) decides whether this XML component was instantiated. The
        // parent path disambiguates repeated types and names in different nodes.
        // Keep ordinary scene/test logs unchanged unless explicitly requested.
        if (const char* diagnostic = ::getenv("ASSIST_SCENE_FACTORY_DIAGNOSTICS");
            diagnostic && *diagnostic && *diagnostic != '0') {
            const auto name = parent->getAttribute("name");
            const std::string instanceName = name && name->hasValue()
                ? name->getValue() : parent->getClassName();
            std::cerr << "[ASSIST_FACTORY] SOFA "
                      << (object ? "created" : "failed") << ' '
                      << std::quoted(parent->getClassName()) << ' '
                      << std::quoted(instanceName) << ' '
                      << std::quoted(root->getPathName()) << std::endl;
        }
        if (object) {
            for (const auto & [name, path] : deferredNumericLinks) {
                auto * data = object->findData(name);
                if (name == "auto" && data) {
                    deferredBoolLinks.emplace_back(data, path);
                    continue;
                }
                if (!data || !data->setParent(path))
                    std::cerr << "[AST Sofa] Cannot resolve " << name << " link "
                              << path << " on " << object->getName() << std::endl;
            }
            if (attr_template) attr_template->bind(object.get());
            if (attr_namespace) attr_namespace->bind(object.get());

            auto assist = sofaplugin::toAssistObject(object);
            AstLoadFactory::invoke(assist,parent);
            assist->setUserCreated();
        } else {
            std::cerr << "Cannot create object type " << parent->getClassName() << " : ";
            const auto & attrs = desc_create.getAttributeMap();
            for (auto a = attrs.cbegin();a!=attrs.cend();a++) {
                std::string val = (std::string) a->second;
                std::cerr << a->first << "=" << val << " ";
            }
            std::cerr << std::endl;
            const auto & err = desc_create.getErrors();

            for(unsigned i=0;i<err.size();i++)
                std::cerr << err[i] <<  std::endl;

        }
    }

    void load_sofa_node(sofa::simulation::Node * root,AstNodeElement * parent) {
        auto new_node = sofa::core::objectmodel::New<sofa::simulation::Node>();
        sofa::core::objectmodel::BaseObjectDescription desc;
        for (auto attr : parent->getAttributes()) {
            if (attr.second->hasValue())
                desc.setAttribute(attr.first,attr.second->getValue());
        }
        new_node->parse(&desc);

        root->addChild(new_node);

        for (auto it=new_node->getDataFields().cbegin();it!=new_node->getDataFields().cend();it++) {
            auto attr = parent->getAttribute((*it)->getName());
            if (attr && attr->hasValue()) attr->bind(sofaplugin::toAssistData(*it));
        }

        for (auto it=new_node->getDataAliases().cbegin();it!=new_node->getDataAliases().cend();it++) {
            auto attr = parent->getAttribute(it->first);
            if (attr && attr->hasValue()) attr->bind(sofaplugin::toAssistData(it->second));
        }

        parent->bind(new_node.get());

        for (auto s : parent->getSections()) {
            for (auto c : s->getChilds()) {
                if (auto node_elmt = c->is<AstNodeElement>())
                    load_tree(new_node.get(),node_elmt);
            }
        }
    }

    void load_tree(sofa::simulation::Node * root,AstNodeElement * parent) {
        if (parent->getClassName() == "include") {
            auto href = parent->getAttribute("href");
            if (!href || !href->hasValue()) {
                std::cerr << "[AST Sofa] XML include requires href" << std::endl;
                return;
            }

            // SOFA's historic XML include allows instance-specific overrides:
            // <include href="write.xml" name="V1" wrec__filename="V1.state"/>
            // The portion before "__" selects a named object in the included
            // graph; the portion after it names the object's data field.
            struct IncludeOverride {
                std::string objectName;
                std::string dataName;
                std::string value;
            };
            std::vector<IncludeOverride> overrides;
            std::string includeName;
            for (const auto & attr : parent->getAttributes()) {
                if (attr.first == "href") continue;
                if (attr.first == "name") {
                    includeName = attr.second->getValue();
                    continue;
                }
                const auto separator = attr.first.find("__");
                if (separator == std::string::npos || separator == 0 ||
                    separator + 2 >= attr.first.size()) {
                    std::cerr << "[AST Sofa] Unsupported XML include attribute "
                              << attr.first << " (expected object__data)" << std::endl;
                    continue;
                }
                overrides.push_back({attr.first.substr(0, separator),
                                     attr.first.substr(separator + 2),
                                     attr.second->getValue()});
            }

            // std::filesystem::absolute() uses the process cwd, which does not
            // reliably follow SOFA's SetDirectory across nested XML includes.
            // Resolve children against their actual containing XML file.
            static thread_local std::vector<std::filesystem::path> includeDirectories;
            const std::filesystem::path hrefPath(href->getValue());
            const auto path = (hrefPath.is_absolute() ? hrefPath :
                includeDirectories.empty() ? std::filesystem::absolute(hrefPath) :
                includeDirectories.back() / hrefPath).lexically_normal();
            std::ifstream stream(path);
            if (!stream) {
                std::cerr << "[AST Sofa] Cannot open XML include " << path << std::endl;
                return;
            }

            static thread_local std::set<std::string> activeIncludes;
            if (!activeIncludes.insert(path.string()).second) {
                std::cerr << "[AST Sofa] Recursive XML include " << path << std::endl;
                return;
            }

            const std::string source((std::istreambuf_iterator<char>(stream)),
                                     std::istreambuf_iterator<char>());
            // Included files have a <Node> document root. The XML AST parser
            // deliberately returns its *children*, so preserve the root when
            // it is a named node and flatten only SOFA's Group/_Group_ roots.
            const std::regex rootTag(R"SOFA(<\s*Node\b([^>]*)>)SOFA");
            std::smatch rootMatch;
            if (!std::regex_search(source, rootMatch, rootTag)) {
                std::cerr << "[AST Sofa] Unsupported XML include root in " << path << std::endl;
                activeIncludes.erase(path.string());
                return;
            }
            const std::regex xmlAttribute(
                R"SOFA(([A-Za-z_][A-Za-z0-9_:\-]*)\s*=\s*(['"])(.*?)\2)SOFA");
            auto wrapped = AstNodeElement::create("Node");
            for (auto it = std::sregex_iterator(rootMatch[1].first,
                                                 rootMatch[1].second, xmlAttribute);
                 it != std::sregex_iterator(); ++it) {
                auto attribute = AstAttribute::create((*it)[1].str());
                attribute->setValue((*it)[3].str());
                wrapped->addAttribute(attribute);
            }
            auto rootName = wrapped->getAttribute("name");
            const bool groupRoot = rootName && rootName->hasValue() &&
                (rootName->getValue() == "Group" || rootName->getValue() == "_Group_");
            if (!includeName.empty()) {
                if (!rootName) {
                    rootName = AstAttribute::create("name");
                    wrapped->addAttribute(rootName);
                }
                rootName->setValue(includeName);
            }

            auto parser = AstParserRegistry::getParserByFilename(path.string());
            auto included = AstRootElement::create();
            std::istringstream input(source);
            if (!parser || !parser->read(input, included.get())) {
                std::cerr << "[AST Sofa] Cannot parse XML include " << path << std::endl;
            } else {
                // Apply overrides to the AST before constructing components:
                // SOFA links/engine inputs must see the overridden value at
                // factory creation time, not only after the graph was loaded.
                wrapped->setSections(included->getSections());
                for (const auto & overrideValue : overrides) {
                    bool found = false;
                    auto patch = [&](auto&& self, AstNodeElement * node) -> void {
                        auto name = node->getAttribute("name");
                        if (name && name->hasValue() &&
                            name->getValue() == overrideValue.objectName) {
                            auto data = node->getAttribute(overrideValue.dataName);
                            if (!data) {
                                data = AstAttribute::create(overrideValue.dataName);
                                node->addAttribute(data);
                            }
                            data->setValue(overrideValue.value);
                            found = true;
                        }
                        for (const auto & section : node->getSections()) {
                            for (const auto & child : section->getChilds()) {
                                if (auto nested = child->is<AstNodeElement>())
                                    self(self, nested);
                            }
                        }
                    };
                    patch(patch, wrapped.get());
                    if (!found) {
                        std::cerr << "[AST Sofa] Include override target not found: "
                                  << overrideValue.objectName << "__"
                                  << overrideValue.dataName << " in " << path << std::endl;
                    }
                }

                // Keep the XML directory until recursive child includes finish.
                // A nested include pushes its own path and restores its parent's.
                includeDirectories.push_back(path.parent_path());
                sofa::helper::system::SetDirectory directory(path.parent_path().string());
                if (groupRoot && includeName.empty()) {
                    for (const auto & section : included->getSections()) {
                        for (const auto & child : section->getChilds()) {
                            if (auto node = child->is<AstNodeElement>())
                                load_tree(root, node);
                        }
                    }
                } else {
                    // A non-Group root or a named include is a real nested
                    // SOFA node. Do not discard its name, attributes or links.
                    load_sofa_node(root, wrapped.get());
                }
                includeDirectories.pop_back();
            }
            activeIncludes.erase(path.string());
            return;
        }

        if (parent->getClassName() == "RequiredPlugin") {
            // Embedded legacy SOFA XML keeps its plugin declarations inside the
            // SofaRoot section. Preserve their original semantics instead of
            // silently discarding them during XML -> Assist TS migration.
            const char * keys[]={"plugin","pluginName","name"};
            for(const char * key:keys) {
                auto attr=parent->getAttribute(key);
                if(!attr || !attr->hasValue() || attr->getValue().empty())
                    continue;
                const std::string name=attr->getValue();
                bool loaded=false;
                if(name.rfind("Sofa",0)==0 || name=="CSparseSolvers") {
                    const auto status=sofa::helper::system::PluginManager::getInstance().loadPlugin(name);
                    loaded=status==sofa::helper::system::PluginManager::PluginLoadStatus::SUCCESS ||
                        status==sofa::helper::system::PluginManager::PluginLoadStatus::ALREADY_LOADED;
                    if (loaded)
                        sofa::core::ObjectFactory::getInstance()->registerObjectsFromPlugin(name);
                } else {
                    loaded=AstPluginState::loadPlugin(name);
                }
                if(!loaded)
                    std::cerr<<"Cannot load required SOFA plugin "<<name<<std::endl;
                break;
            }
            return;
        }

        if (parent->getClassName() == "Node") {
            load_sofa_node(root,parent);
        } else {
            load_sofa_object(root,parent);
        }
    }

    sofa::helper::system::SetDirectory setSofaCurrentDirectory(sofaplugin::SofaRoot * root) {
        //        std::cout << "ADD SOFA PATH = " << assist::core::helper::FileRepository::getParentDirectory(assist::core::helper::FileRepository::getScenePath()) << std::endl;
        sofa::helper::system::DataRepository.addLastPath(assist::core::helper::FileRepository::getParentDirectory(assist::core::helper::FileRepository::getScenePath()));

        if (root->d_sofa_path.getValue().empty())
            return sofa::helper::system::SetDirectory(core::helper::FileRepository::getScenePath());

        std::string path = assist::core::helper::FileRepository::getFullPath(root->d_sofa_path.getValue());

        if (! assist::core::helper::FileRepository::exists(path)) {
            std::cerr << "Cannot set sofa path to " << root->d_sofa_path.getValue() << std::endl;
            return sofa::helper::system::SetDirectory(core::helper::FileRepository::getScenePath());
        }

        if (assist::core::helper::FileRepository::isDirectory(path)) {
            sofa::helper::system::DataRepository.addLastPath(path+"/");
            return sofa::helper::system::SetDirectory(path+"/");
        } else {
            auto parent = assist::core::helper::FileRepository::getParentDirectory(path);
            sofa::helper::system::DataRepository.addLastPath(parent+"/");
            return sofa::helper::system::SetDirectory(parent+"/");
        }
    }

    core::BaseConnectable * getAssistConnectable(sofaplugin::SofaRoot * root,const std::string & path) {
        if(auto res = root->getLink(path)) return res;
        if (auto res = root->findDataIn(path)) return res;
        if (auto res = root->findDataOut(path)) return res;
        return NULL;
    }

    //core::BaseLocalTask * getTaskObject(sofaplugin::SofaRoot * root,const std::string & name) {
    //    for (unsigned i=0;i<root->getTasks().size();i++) {
    //        core::BaseLocalTask * input = root->getTasks()[i]->asInput()->getFromName(name);
    //        if (input) return input;
    //    }

    //    return NULL;
    //}

    core::BaseConnectable * getSofaConnectable(sofaplugin::SofaRoot * root,const std::string & path,unsigned n) {
        const std::string objectPath = std::string("@") + path.substr(0, n);
        sofa::core::objectmodel::BaseObject * owner = nullptr;
        if (!root->getSofaObject()->findLinkDest(owner, objectPath.c_str(), nullptr)
            || !owner) {
            std::cerr << "[AST Sofa] Cannot find object " << objectPath << std::endl;
            return nullptr;
        }
        const std::string dataName = path.substr(n + 1);
        if (auto * data = owner->findData(dataName))
            return sofaplugin::toAssistData(data);
        std::cerr << "[AST Sofa] Cannot find data '" << dataName
                  << "' in " << objectPath << std::endl;
        return nullptr;
    }


    core::BaseConnectable * getNamedObject(sofaplugin::SofaRoot * root,const std::string & path) {
        auto n = path.find('.');

        if (n==path.npos) return getAssistConnectable(root,path);
        else return getSofaConnectable(root,path,n);

        return NULL;
    }

    bool load(sofaplugin::SofaRoot * root,AstElement * elmt) {
        AstNodeElement * parent = elmt->as<AstNodeElement>();
        if (!parent) return false;

        deferredBoolLinks.clear();

        sofa::core::objectmodel::BaseObjectDescription desc;
        // "sofa__Node__Object__data" is a TS-safe qualified SOFA input.
        // SOFA objects are created by @xml, so its inputs must be bound later.
        std::vector<std::pair<std::string, AstAttribute::SPtr>> deferredSofaData;
        for (auto attr : parent->getAttributes()) {
            if (attr.first.rfind("sofa__", 0) == 0) {
                deferredSofaData.push_back(attr);
                continue;
            }
            if (auto p = root->getParam(attr.first)) {
                AstLoadFactory::invoke(p,parent);
            } else if (auto n = getNamedObject(root,attr.first)) {
                AstLoadFactory::invoke(n,parent);
            } /*else if (auto n = getTaskObject(root,attr->Value())) {
                AstLoadFactory::invoke(n,parent);
            }*/ else if (attr.second->hasValue()){
                desc.setAttribute(attr.first,attr.second->getValue() );
            }
        }
        root->getSofaObject()->parse(&desc);
        parent->bind(root);

        //This set directory set the current dir while loading sofa.
        //At delete it restor the current dir to the previous value
        auto dir = setSofaCurrentDirectory(root);
        std::cout << "[AST Sofa] Init Sofa DIR = " << dir.GetCurrentDir() << std::endl;

        // @plugins loads shared libraries through ASSIST; SOFA must also run
        // their registration entry points before parsing the embedded XML.
        // CSparseSolvers is a SOFA plugin without the usual Sofa.* prefix.
        std::set<std::string> loadedPlugins;
        core::helper::PluginRepository::getLoadedPlugins(loadedPlugins);
        core::helper::PluginRepository::getInternalLibs(loadedPlugins);
        for (const auto & name : loadedPlugins) {
            if (name.rfind("Sofa.Component.", 0) != 0 &&
                name.rfind("Sofa.GL.Component.", 0) != 0 &&
                name != "SofaCUDA.Component" &&
                name != "CSparseSolvers") continue;
            const auto status = sofa::helper::system::PluginManager::getInstance().loadPlugin(name);
            if (status == sofa::helper::system::PluginManager::PluginLoadStatus::SUCCESS ||
                status == sofa::helper::system::PluginManager::PluginLoadStatus::ALREADY_LOADED)
                sofa::core::ObjectFactory::getInstance()->registerObjectsFromPlugin(name);
            else
                std::cerr << "Cannot load required SOFA plugin " << name << std::endl;
        }

        // Source-verified legacy provider: mSofaSolver registers MEulerImplicit
        // through MEulerImplicitSolverClass.addAlias("MEulerImplicit").
        // This older XML often lost RequiredPlugin metadata during TS migration.
        // Lazily load only when an active XML tag needs this exact provider;
        // leave the XML class, physics and solver links unchanged.
        static const std::regex legacyMEulerTag(R"(<\s*MEulerImplicit\b)");
        static const std::regex xmlComment(R"(<!--[\s\S]*?-->)");
        bool needsLegacyMEuler = false;
        for (const auto & section : parent->getSections()) {
            const auto withoutComments =
                std::regex_replace(section->getSourceText(), xmlComment, "");
            if (std::regex_search(withoutComments, legacyMEulerTag)) {
                needsLegacyMEuler = true;
                break;
            }
        }
        if (needsLegacyMEuler && !loadedPlugins.count("mSofaSolver")) {
            if (!AstPluginState::loadPlugin("mSofaSolver"))
                std::cerr << "[AST Sofa] Cannot load required legacy mSofaSolver "
                             "for MEulerImplicit" << std::endl;
        }

        for (auto s : parent->getSections()) {
            // The XML parser consumes RequiredPlugin entries before producing
            // child nodes. Register public SOFA components before that parse.
            for (const auto& name : legacy_xml::requiredSofaPlugins(s->getSourceText())) {
                const auto status=sofa::helper::system::PluginManager::getInstance().loadPlugin(name);
                if(status!=sofa::helper::system::PluginManager::PluginLoadStatus::SUCCESS &&
                   status!=sofa::helper::system::PluginManager::PluginLoadStatus::ALREADY_LOADED)
                    std::cerr<<"Cannot load required SOFA plugin "<<name<<std::endl;
                else
                    sofa::core::ObjectFactory::getInstance()->registerObjectsFromPlugin(name);
            }
            s->setParser("xml");
            s->bind(root);
            for (AstElementPtr c : s->getChilds()) {
                if (auto node_elmt = c->is<AstNodeElement>())
                    load_tree(root->getSofaObject(),node_elmt);
            }
        }

        // Boolean links can point to objects declared later in the same XML.
        // Install them after the whole SOFA tree exists; parsing their @path
        // as a boolean would otherwise silently turn them into true.
        for (const auto & [data, path] : deferredBoolLinks) {
            if (!data->setParent(path))
                std::cerr << "[AST Sofa] Cannot resolve " << data->getName()
                          << " link " << path << std::endl;
        }
        deferredBoolLinks.clear();

        // Bind native Assist outputs to SOFA Data *after* XML construction.
        // Use AST's existing typed connection loader so links remain editable
        // and react to changes in the native Abaqus reader.
        for (const auto & binding : deferredSofaData) {
            std::string path = binding.first.substr(6);
            std::size_t offset = 0;
            while ((offset = path.find("__", offset)) != std::string::npos) {
                path.replace(offset, 2, "/");
                ++offset;
            }
            const auto dot = path.rfind('/');
            if (dot == std::string::npos) {
                std::cerr << "[AST Sofa] Invalid qualified data name "
                          << binding.first << std::endl;
                continue;
            }
            path[dot] = '.';
            path.insert(path.begin(), '/');
            auto * target = getNamedObject(root, path);
            auto * data = dynamic_cast<sofaplugin::AssistSofaParamsWrapper *>(target);
            if (!data) {
                std::cerr << "[AST Sofa] Cannot bind qualified input "
                          << binding.first << " (" << path << ")" << std::endl;
                continue;
            }
            if (binding.second->hasValue())
                data->setValueString(binding.second->getValue());
            if (binding.second->hasConnection()) {
                load_connections<sofaplugin::AssistSofaParamsWrapper,
                    AST_AssistSofaParamsWrapper::AssistSofaConnectionLoading>(
                        data, binding.second);
            }
            binding.second->bind(data);
        }

        return true;
    }


    void save_child_nodes(sofa::simulation::Node * node,AstSectionElement * section) {
        for (unsigned i=0;i<node->object.size();i++) {
            sofaplugin::AssistSofaObjectWrapper * assist = sofaplugin::toAssistObject(node->object[i]);
            if (assist->getClassName() == "RequiredPlugin") continue;
            if (assist->isDynamicCreation()) continue;

            // A SOFA factory alias (e.g. EulerImplicitSolver) can resolve to
            // a different runtime class (EulerImplicitIntegrationScheme).
            // Emit the source class so incremental AST matching does not
            // duplicate the same object under both names on every save.
            const auto loaded = assist->internalData().get<
                AST_BaseAssistSofaWrapper::SofaNodeLoaded>();
            const auto& className = loaded && !loaded->m_originalClassName.empty()
                ? loaded->m_originalClassName : assist->getClassName();
            auto sofa = AstNodeElement::create(className);

            if (assist->getSofa()->getTemplateName().size()) {
                auto attr_template = AstAttribute::create("template");
                attr_template->setValue(assist->getSofa()->getTemplateName());
                sofa->addAttribute(attr_template);
                attr_template->bind(assist->getSofa());
            }

//            if (assist->getSofa()->getNameSpaceName().size()) {
//                auto attr_namespace = AstAttribute::create("namespace");
//                attr_namespace->setValue(assist->getSofa()->getNameSpaceName());
//                sofa->addAttribute(attr_namespace);
//                attr_namespace->bind(node);
//            }

//            sofa->setTemplalte(assist->getSofa()->getTemplateName());
            // sofa->setNamespace(assist->getSofa()->getNameSpaceName());

            section->addChild(sofa);
            AstSaveFactory::invoke(assist,sofa.get());
            // sofa->bind(assist->getSofa());
        }

        for (unsigned i=0;i<node->child.size();i++) {
            auto n = AstNodeElement::create("Node");

            auto attr_name = AstAttribute::create("name");
            attr_name->setValue(node->child[i]->getName());
            attr_name->bind(node->child[i].get());
            n->addAttribute(attr_name);

            auto node_section = AstSectionElement::create();
            save_child_nodes(node->child[i].get(),node_section.get());
            if (node_section->getChilds().size()) n->addSection(node_section);

            section->addChild(n);
            n->bind(node->child[i].get());
        }


    }


    bool save(sofaplugin::SofaRoot * node,AstElement * elmt) {
        AstNodeElement * root = elmt->as<AstNodeElement>();
        if (!root) return false;

        root->bind(node);

//        root->getParent()->addNewLine();

        AST_ParamsContainer::save(node,root);
        AST_BaseLinkContainer::save(node,root);

        auto section = AstSectionElement::create();
        section->bind(node);
        section->setParser("xml");
        save_child_nodes(node->getSofaObject(),section.get());
        if (section->getChilds().size()) root->addSection(section);

        return true;
    }


    static core::BaseConnectable* get_connectable_sofa_object(sofa::core::objectmodel::BaseComponent* sofa,const AstConnectionPath & path) {
        auto wrapper = sofaplugin::toAssistObject(sofa);
        if (!wrapper) return NULL;

        for (auto c : wrapper->getConnectable()) {
            if (path.node_attribute == c->getName())
                return c;
        }

        return NULL;
    }

    static core::BaseConnectable* get_connectable_sofa_node(sofa::simulation::Node* node, const AstConnectionPath & path) {
        // --- normalisation : enlever les séparateurs initiaux ---
        std::string p = path.node_attribute;
        while (!p.empty() && (p[0] == '/' || p[0] == '.'))
            p.erase(p.begin());

        // --- découpe premier token ---
        size_t pos = std::min(
            p.find('.') == std::string::npos ? p.size() : p.find('.'),
            p.find('/') == std::string::npos ? p.size() : p.find('/')
        );

        std::string token = (pos == p.size()) ? p : p.substr(0, pos);
        std::string rest  = (pos == p.size()) ? "" : p.substr(pos + 1);

        if (rest.empty()) {
            auto assist_node = sofaplugin::toAssistNode(node);
            for (auto c : assist_node->getConnectable()) {
                if (c->getName() == token)
                    return c;
            }
            return NULL;
        }

        auto& obj = node->object;
        for (unsigned i = 0; i < obj.size(); i++) {
            if (!obj[i]) continue;
            if (obj[i]->getClassName() == "RequiredPlugin") continue;

            if (obj[i]->getName() == token) {
                return AstGetConnectableFactory::invoke(obj[i].get(),{"",rest});
            }
        }

        // --- recherche node enfant ---
        auto& child = node->child;
        for (unsigned i = 0; i < child.size(); i++) {
            auto childNode = child[i].get();
            if (!childNode) continue;

            if (childNode->getName() == token) {
                return get_connectable_sofa_node(childNode,{"",rest});
            }
        }

        return NULL;
    }

    static core::BaseConnectable* get_connectable_sofa_root(sofaplugin::SofaRoot* root, const AstConnectionPath & path) {
        return get_connectable_sofa_node(root, path);
    }

    static core::BaseConnectable* get_connectable_AssistSofaContext(sofaplugin::AssistSofaContext* ctx, const AstConnectionPath & path) {
        auto n = path.node_attribute.find('.');

        if (n == path.node_attribute.npos) { //no '.' ==> assist pin
            const std::string & nodeName = path.node_attribute;

            for (auto c : ctx->getLinks()) if (c->getName() == nodeName) return c;
            for (auto d : ctx->getDataIn()) if (d->getName() == nodeName) return d;
            for (auto d : ctx->getDataOut()) if (d->getName() == nodeName) return d;

            for (unsigned i=0;i<ctx->getTasks().size();i++) {
                auto task = ctx->getTasks()[i];
                for (auto p : task->get_inputs()) {
                    if (auto c = dynamic_cast<core::BaseConnectable*>(p)) {
                        if (c->getName() == nodeName) return c;
                    }
                }

                for (auto signal_out : ctx->getOutputSignals())
                    if (signal_out->getName() == nodeName) return signal_out;
            }

            std::cerr << ctx->getName() << "\n";
            std::cout << path << "\n";
            std::cerr << "[AstGetConnectableFactory] must access data" << std::endl;
            return NULL;
        } else {
            std::string nodeName = path.node_attribute.substr(0, n);
            std::string restPayload = path.node_attribute.substr(n + 1);


            for (auto node : ctx->object.getValue()) {
                auto assist_node = sofaplugin::toAssistObject(node.get());
                if (assist_node->getName() == nodeName) {
                    return AstGetConnectableFactory::invoke(assist_node, {"",restPayload.c_str()});
                }
            }

            for (auto node : ctx->child.getValue()) {
                auto assist_node = sofaplugin::toAssistNode(node.get());
                if (assist_node->getName() == nodeName) {
                    return AstGetConnectableFactory::invoke(assist_node, {"",restPayload.c_str()});
                }
            }

            std::cerr << "No node found with name: " << nodeName << std::endl;
            return NULL;
        }
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<sofaplugin::SofaRoot>(&load);
        AstSaveFactory::add<sofaplugin::SofaRoot>(&save);
        // Hybrid ASSIST tasks own their SOFA subtree; load their ASSIST pins
        // rather than treating them as scene roots (or choosing ambiguously).
        AstLoadFactory::add<sofaplugin::AssistSofaContext>(&AST_BaseNode::load);
        AstSaveFactory::add<sofaplugin::AssistSofaContext>(&AST_BaseNode::save);

        AstGetConnectableFactory::add<sofa::core::objectmodel::BaseComponent>(&get_connectable_sofa_object);
        AstGetConnectableFactory::add<sofaplugin::SofaRoot>(&get_connectable_sofa_root);
        AstGetConnectableFactory::add<sofa::simulation::Node>(&get_connectable_sofa_node);
        AstGetConnectableFactory::add<sofaplugin::AssistSofaContext>(&get_connectable_AssistSofaContext);
    }

}

}
