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
#include <assist/ast/binding/AST_BlockNode.h>
#include <assist/ast/binding/LegacyXmlPluginScan.h>
#include <assist/ast/binding/SofaAstDataPath.h>
#include <assist/ast/AstParser.h>
#include <assist/core/helper/PluginRepository.h>
#include <assist/core/helper/FileRepository.h>
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <iomanip>
#include <fstream>
#include <iterator>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
#include <unordered_set>

namespace assist::ast {

namespace AST_SofaRoot {

    inline thread_local std::vector<std::pair<sofa::core::objectmodel::BaseData *, std::string>> deferredBoolLinks;

    inline bool reject_direct_self_data_links(AstNodeElement* element) {
        const auto name = element->getAttribute("name");
        if (!name || !name->hasValue()) return false;

        const std::string& nameValue = name->getValue();
        static const std::string nameSuffix = ".name";
        if (nameValue.size() <= nameSuffix.size() ||
            nameValue.compare(nameValue.size() - nameSuffix.size(),
                              nameSuffix.size(), nameSuffix) != 0)
            return false;

        const std::string selfPrefix =
            nameValue.substr(0, nameValue.size() - nameSuffix.size());
        bool rejected = false;
        for (const auto& [field, attribute] : element->getAttributes()) {
            if (!attribute || !attribute->hasValue()) continue;
            const std::string expected = selfPrefix + "." + field;
            if (attribute->getValue() != expected) continue;
            std::cerr << "[AST Sofa] Rejected direct self Data link on "
                      << element->getClassName() << "." << field
                      << " (" << expected << ")" << std::endl;
            rejected = true;
        }
        return rejected;
    }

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
        // A serialized SOFA graph can contain links from each Data back to
        // itself (for example name="@/Object.name"). SOFA's DDG recursion
        // cannot represent such a model; reject it instead of partially
        // constructing an object with invented defaults or overflowing.
        if (reject_direct_self_data_links(parent)) return;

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
        else if (className == "MTetrahedronFEMForceField" ||
                 className == "SofaTetrahedronHyperelasticityFEMForceField" ||
                 className == "CudaSofaTetrahedronHyperelasticityFEMForceField")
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
                 attr.first == "external_points" || attr.first == "inputIndex" ||
                 attr.first == "iTetra" || attr.first == "saggingIdx" ||
                 attr.first == "sliddingIdx" || attr.first == "inputIndices" ||
                 attr.first == "first_point" || attr.first == "second_point" ||
                 attr.first == "isodof" || attr.first == "nestedDissectionLevel" ||
                 attr.first == "diagToplot" || attr.first == "accToplot" ||
                 attr.first == "auto")) {
                deferredNumericLinks.emplace_back(attr.first, value);
                continue;
            }

            // Resolve ASSIST's virtual asset prefix before SOFA parses the
            // value. This works for DataFileName as well as components which
            // use plain strings/std::ifstream, while the AST retains the
            // portable Assets/... spelling for save. A writable RWTransform
            // filename is an output path and must not resolve to an input.
            if (value.rfind("Assets/", 0) == 0) {
                const auto write = parent->getAttribute("write");
                const bool writableTransform =
                    parent->getClassName() == "RWTransform" &&
                    attr.first == "filename" && write &&
                    (write->getValue() == "true" || write->getValue() == "1");
                if (!writableTransform) {
                    const auto resolved = core::helper::FileRepository::getFullPath(value);
                    if (!resolved.empty()) {
                        desc_create.setAttribute(attr.first, resolved);
                        continue;
                    }
                }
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
        if (reject_direct_self_data_links(parent)) return;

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
            // graph; the portion after it names the object's data field. A bare
            // attribute keeps SOFA's original behavior and replaces that data
            // field on every included object that already declares it.
            struct IncludeOverride {
                std::string objectName;
                std::string dataName;
                std::string value;
                bool global{false};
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
                if (separator == std::string::npos) {
                    overrides.push_back({{}, attr.first, attr.second->getValue(), true});
                    continue;
                }
                if (separator == 0 || separator + 2 >= attr.first.size()) {
                    std::cerr << "[AST Sofa] Unsupported XML include attribute "
                              << attr.first << " (expected object__data)" << std::endl;
                    continue;
                }
                overrides.push_back({attr.first.substr(0, separator),
                                     attr.first.substr(separator + 2),
                                     attr.second->getValue(), false});
            }

            // std::filesystem::absolute() uses the process cwd, which does not
            // reliably follow SOFA's SetDirectory across nested XML includes.
            // Resolve children against their actual containing XML file.
            static thread_local std::vector<std::filesystem::path> includeDirectories;
            const std::filesystem::path hrefPath(href->getValue());
            auto path = (hrefPath.is_absolute() ? hrefPath :
                includeDirectories.empty() ? std::filesystem::absolute(hrefPath) :
                includeDirectories.back() / hrefPath).lexically_normal();

            // Keep the historical scene-relative lookup first, then resolve
            // virtual ASSIST asset mounts (for example Assets/...) exactly as
            // mesh loaders and other SOFA data fields do.  Nested relative
            // includes still remain relative to their containing XML file.
            if (!std::filesystem::exists(path)) {
                const auto repositoryPath =
                    assist::core::helper::FileRepository::getFullPath(href->getValue());
                if (!repositoryPath.empty()) path = repositoryPath;
            }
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
            // The XML AST parser returns a document root's children. Preserve
            // the root itself: SOFA includes may contain either a Node or one
            // component such as a force field or solver.
            const std::regex rootTag(
                R"SOFA(<\s*([A-Za-z_][A-Za-z0-9_.:-]*)\b([^>]*)>)SOFA");
            std::smatch rootMatch;
            if (!std::regex_search(source, rootMatch, rootTag)) {
                std::cerr << "[AST Sofa] Unsupported XML include root in " << path << std::endl;
                activeIncludes.erase(path.string());
                return;
            }
            const std::regex xmlAttribute(
                R"SOFA(([A-Za-z_][A-Za-z0-9_:\-]*)\s*=\s*(['"])(.*?)\2)SOFA");
            const std::string rootClass = rootMatch[1].str();
            auto wrapped = AstNodeElement::create(rootClass);
            for (auto it = std::sregex_iterator(rootMatch[2].first,
                                                 rootMatch[2].second, xmlAttribute);
                 it != std::sregex_iterator(); ++it) {
                auto attribute = AstAttribute::create((*it)[1].str());
                attribute->setValue((*it)[3].str());
                wrapped->addAttribute(attribute);
            }
            auto rootName = wrapped->getAttribute("name");
            const bool groupRoot = rootClass == "Node" && rootName && rootName->hasValue() &&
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
                        auto data = node->getAttribute(overrideValue.dataName);
                        const bool matchesNamedObject =
                            name && name->hasValue() &&
                            name->getValue() == overrideValue.objectName;
                        if ((overrideValue.global && data) || matchesNamedObject) {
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
                    if (!found && !overrideValue.global) {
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
                    // A non-Group root is a real SOFA node or component. Do
                    // not discard its type, name, attributes, or links.
                    load_tree(root, wrapped.get());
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

    static core::BaseConnectable* get_connectable_sofa_node(
        sofa::simulation::Node* node, const AstConnectionPath& path);

    core::BaseConnectable * getSofaConnectable(sofaplugin::SofaRoot * root,const std::string & path,unsigned n) {
        // Prefer the historical model-independent walker. It understands
        // direct root Data and the redundant 'root/' segment in old TS scenes.
        if (auto* found = get_connectable_sofa_node(root->getSofaObject(), {"", path}))
            return found;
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

    // MIGRATION WINDOW (2026): keep old SofaRoot TS attribute names readable.
    // When every historical scene has been resaved, remove this compatibility
    // collection, but keep the *read-only* deep-path factory for tools such as
    // shared memory that intentionally address unexported SOFA Data.
    bool load(sofaplugin::SofaRoot * root,AstElement * elmt) {
        AstNodeElement * parent = elmt->as<AstNodeElement>();
        if (!parent) return false;

        deferredBoolLinks.clear();

        // Restore dynamic Assist child exports before the legacy SOFA path
        // reader sees dotted attributes such as Child.data.
        AST_BlockNode::load_dynamic_data_exports(root,parent);

        sofa::core::objectmodel::BaseObjectDescription desc;
        // "sofa__Node__Object__data" is a TS-safe qualified SOFA input.
        // SOFA objects are created by @xml, so its inputs must be bound later.
        // Read canonical paths first so they win over both earlier spellings
        // if an incremental/transition file contains the same export twice.
        std::vector<std::pair<std::string, AstAttribute::SPtr>> deferredSofaData;
        std::vector<std::pair<std::string, AstAttribute::SPtr>> deferredLegacySofaData;
        for (auto attr : parent->getAttributes()) {
            // Runtime Block exports have already been consumed above.
            if (attr.second && attr.second->getBind()) continue;
            if (sofa_data_path::isCanonicalPath(attr.first)) {
                deferredSofaData.push_back(attr);
                continue;
            }
            if (sofa_data_path::isQualified(attr.first)) {
                deferredLegacySofaData.push_back(attr);
                continue;
            }
            if (auto* p = root->getParam(attr.first)) {
                AstLoadFactory::invoke(p,parent);
            } else if (sofa_data_path::isLegacyDeepAttribute(attr.first)) {
                // Legacy Foo.Bar.data / Foo/Bar.data are resolved only after
                // parsing the embedded XML. Never send these TS attributes to
                // SOFA's Node::parse() as unknown node properties.
                deferredLegacySofaData.push_back(attr);
            } else if (auto* n = getNamedObject(root,attr.first)) {
                AstLoadFactory::invoke(n,parent);
            } else if (attr.second->hasValue()) {
                desc.setAttribute(attr.first,attr.second->getValue());
            }
        }
        root->getSofaObject()->parse(&desc);
        // Keep the literal source for root-level SOFA Data. A simulation can
        // update dt/gravity, but that does not opt in to saving the new values.
        for (const char* name : {"dt", "gravity"}) {
            auto source = parent->getAttribute(name);
            if (!source || !source->hasValue()) continue;
            if (auto* data = root->getSofaObject()->findData(name)) {
                if (auto* wrapped = sofaplugin::toAssistData(data)) {
                    if (auto* status = AstSaveStatus::forData(wrapped))
                        status->setLoadedValue(source->getValue(),
                                               wrapped->getNbModification());
                    source->bind(wrapped);
                }
            }
        }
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
                name != "Sofa.GUI.Component" &&
                name != "SofaCUDA.Component" &&
                name != "ArticulatedSystemPlugin" &&
                name != "InverseSimuPlugin" &&
                name != "SperryPlugin" &&
                name != "CSparseSolvers") continue;
            auto& pluginManager = sofa::helper::system::PluginManager::getInstance();
            const auto resolvedPlugin = pluginManager.findPlugin(name);
            const auto& pluginKey = resolvedPlugin.empty() ? name : resolvedPlugin;
            const auto status = pluginManager.loadPlugin(pluginKey);
            if (status == sofa::helper::system::PluginManager::PluginLoadStatus::SUCCESS ||
                status == sofa::helper::system::PluginManager::PluginLoadStatus::ALREADY_LOADED)
                sofa::core::ObjectFactory::getInstance()->registerObjectsFromPlugin(pluginKey);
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

        std::vector<std::string> originalXmlSources;
        for (auto s : parent->getSections()) {
            if (s && s->hasSourceText())
                originalXmlSources.push_back(s->getSourceText());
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
            // Old XML documents wrap their scene in a <Node>, commonly
            // named "root". This is the existing SofaRoot, not a child.
            // A genuine fragment <Node name="test"> remains a child. Ignore
            // top-level whitespace/comments when identifying a single root:
            // the XML AST deliberately retains these formatting elements.
            const auto& topLevel = s->getChilds();
            AstNodeElement* onlyNode = nullptr;
            bool multipleNodes = false;
            for (const auto& item : topLevel) {
                if (!item) continue;
                if (auto* node = item->is<AstNodeElement>()) {
                    if (onlyNode) {
                        multipleNodes = true;
                        break;
                    }
                    onlyNode = node;
                }
            }
            std::string documentName;
            if (onlyNode) {
                if (auto name = onlyNode->getAttribute("name"))
                    if (name->hasValue()) documentName = name->getValue();
            }
            // Complete XML documents (including file: references) always
            // describe SofaRoot itself, even if the document has a custom
            // root name. Inline @xml fragments, by contrast, treat a named
            // <Node name="test"> as a genuine SOFA child.
            const std::string& rawSource = s->getSourceText();
            const auto first = rawSource.find_first_not_of(" \t\r\n");
            const bool completeDocument = first != std::string::npos &&
                (rawSource.compare(first, 5, "<?xml") == 0 ||
                 rawSource.compare(first, 5, "file:") == 0);
            const bool documentRoot = !multipleNodes && onlyNode &&
                onlyNode->getClassName() == "Node" &&
                (completeDocument || sofa_data_path::isLegacyDocumentRootName(
                    documentName, root->getSofaObject()->getName()));
            if (documentRoot) {
                auto* nodeElmt = onlyNode;
                sofa::core::objectmodel::BaseObjectDescription rootDesc;
                // The XML document root and the Assist SofaRoot are the same
                // object.  Parsing its XML name would rename the Assist node
                // (e.g. SofaRoot0 -> root) and break external TS connections
                // targeting that declared name.  Preserve the Assist identity;
                // child SOFA node names and all other root attributes still load.
                for (const auto& attr : nodeElmt->getAttributes())
                    if (attr.first != "name" && attr.second && attr.second->hasValue())
                        rootDesc.setAttribute(attr.first, attr.second->getValue());
                root->getSofaObject()->parse(&rootDesc);
                nodeElmt->bind(root->getSofaObject());
                for (auto innerSection : nodeElmt->getSections())
                    for (const auto& child : innerSection->getChilds())
                        if (auto* innerNode = child->is<AstNodeElement>())
                            load_tree(root->getSofaObject(), innerNode);
            } else {
                for (AstElementPtr c : topLevel)
                    if (auto node_elmt = c->is<AstNodeElement>())
                        load_tree(root->getSofaObject(),node_elmt);
            }
        }

        // Remember the literal @xml even if some SOFA components could not be
        // instantiated; ordinary (non-incremental) saves also need it.
        root->setOriginalSofaXmlSources(originalXmlSources);

        // XML proxy markers describe the public SofaRoot boundary. Loading
        // the Data itself may also expose it on an intermediate SofaNode, but
        // external ASSIST links resolve against SofaRoot, not that child.
        const auto restoreXmlExports = [&](auto&& self, AstElement* element,
                                           sofaplugin::AssistSofaObjectWrapper* owner) -> void {
            if (!element) return;
            if (auto* node = element->is<AstNodeElement>())
                owner = node->getClassName() != "Node" && node->getBind()
                    ? static_cast<sofaplugin::AssistSofaObjectWrapper*>(node->getBind())
                    : nullptr;
            if (auto* params = element->is<AstParamContainer>()) {
                for (const auto& [_, attr] : params->getAttributes()) {
                    if (!attr ||
                        (!attr->isInProxyExported() && !attr->isOutProxyExported()))
                        continue;
                    core::BaseConnectable* data = nullptr;
                    if (owner)
                        for (auto* candidate : owner->getConnectable())
                            if (candidate->getName() == attr->getName()) { data = candidate; break; }
                    // Native SOFA Data are already exported by their own AST
                    // loader. Match the bound endpoint without casting void*.
                    if (!data) {
                        for (auto* proxy : root->inputProxies())
                            if (attr->isInProxyExported() &&
                                proxy->getName() == attr->getInProxyExport())
                                { data = proxy->getConnectable(); break; }
                    }
                    if (!data) {
                        for (auto* proxy : root->outputProxies())
                            if (attr->isOutProxyExported() &&
                                proxy->getName() == attr->getOutProxyExport())
                                { data = proxy->getConnectable(); break; }
                    }
                    if (!data) {
                        continue;
                    }
                    if (attr->isInProxyExported()) {
                        if (auto* proxy = data->exportInputToContext(root, attr->getInProxyExport(), true))
                            proxy->setOrigin(core::BaseProxy::Origin::Component);
                        else
                            std::cerr << "[AST Sofa] Cannot restore input proxy '"
                                      << attr->getInProxyExport() << "'." << std::endl;
                    }
                    if (attr->isOutProxyExported()) {
                        if (auto* proxy = data->exportOutputToContext(root, attr->getOutProxyExport(), true))
                            proxy->setOrigin(core::BaseProxy::Origin::Component);
                        else
                            std::cerr << "[AST Sofa] Cannot restore output proxy '"
                                      << attr->getOutProxyExport() << "'." << std::endl;
                    }
                }
            }
            if (auto* section = element->is<AstSectionElement>())
                for (const auto& child : section->getChilds()) self(self, child.get(), owner);
            if (auto* node = element->is<AstNodeElement>())
                for (const auto& section : node->getSections()) self(self, section.get(), owner);
        };
        for (const auto& section : parent->getSections())
            if (section) restoreXmlExports(restoreXmlExports, section.get(), nullptr);

        // Boolean links can point to objects declared later in the same XML.
        // Install them after the whole SOFA tree exists; parsing their @path
        // as a boolean would otherwise silently turn them into true.
        for (const auto & [data, path] : deferredBoolLinks) {
            if (!data->setParent(path))
                std::cerr << "[AST Sofa] Cannot resolve " << data->getName()
                          << " link " << path << std::endl;
        }
        deferredBoolLinks.clear();

        // New exports use ./Node/Object.data; old sofa__... and legacy
        // dotted names remain readable for the migration only. The SOFA
        // XML must be parsed before these paths can be resolved.
        std::unordered_set<sofaplugin::AssistSofaParamsWrapper*> loadedCanonical;
        const auto loadSofaBinding = [&](const std::pair<std::string, AstAttribute::SPtr>& binding,
                                         bool legacy) {
            const std::string path = sofa_data_path::isQualified(binding.first)
                ? sofa_data_path::decode(binding.first) : binding.first;
            if (path.empty()) {
                std::cerr << "[AST Sofa] Invalid SOFA data attribute '"
                          << binding.first << "'" << std::endl;
                return;
            }
            core::BaseConnectable* target = nullptr;
            if (path.find_first_of("./") == std::string::npos) {
                // The name belongs to this SOFA root itself, not an ASSIST
                // param/link with the same spelling.
                target = sofaplugin::toAssistData(root->getSofaObject()->findData(path));
            } else {
                // Current slash paths and older dotted paths are both
                // resolved by the SOFA hierarchy walker, independent of
                // ASSIST's proxy factory. The walk has no export side effect.
                target = get_connectable_sofa_node(root->getSofaObject(), {"", path});
                if (!target) target = getNamedObject(root, path);
            }
            auto* data = dynamic_cast<sofaplugin::AssistSofaParamsWrapper*>(target);
            if (!target) {
                std::cerr << "[AST Sofa] Cannot bind "
                          << (legacy ? "legacy" : "qualified") << " SOFA endpoint '"
                          << binding.first << "' (" << path << ")" << std::endl;
                return;
            }
            if (legacy && data && loadedCanonical.count(data)) {
                // When a transitional file contains both forms, the canonical
                // one wins without connecting the same input twice.
                binding.second->bind(data);
                return;
            }
            if (binding.second->isInProxyExported()) {
                if (auto* proxy = target->exportInputToContext(root, binding.second->getInProxyExport()))
                    proxy->setOrigin(core::BaseProxy::Origin::Component);
                else std::cerr << "[AST Sofa] Cannot export input '" << binding.first << "' to SofaRoot." << std::endl;
            }
            if (binding.second->isOutProxyExported()) {
                if (auto* proxy = target->exportOutputToContext(root, binding.second->getOutProxyExport()))
                    proxy->setOrigin(core::BaseProxy::Origin::Component);
                else std::cerr << "[AST Sofa] Cannot export output '" << binding.first << "' to SofaRoot." << std::endl;
            }
            if (data && binding.second->hasValue())
                data->setValueString(binding.second->getValue());
            if (data && binding.second->hasConnection()) {
                load_connections<sofaplugin::AssistSofaParamsWrapper,
                    AST_AssistSofaParamsWrapper::AssistSofaConnectionLoading>(
                        data, root->getParent(), binding.second);
            }
            binding.second->bind(target);
            if (!legacy && data) loadedCanonical.insert(data);
        };
        for (const auto& binding : deferredSofaData) loadSofaBinding(binding, false);
        for (const auto& binding : deferredLegacySofaData) loadSofaBinding(binding, true);

        // Restore public SOFA routes after the XML and both loader formats.
        // Legacy deep AST paths remain readable, but new saves use public
        // BlockNode aliases plus canonical ./Node/Object.data metadata.
        AST_BlockNode::load_parent_proxy_exports(root,parent);
        load_proxy_connections(root,parent);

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


    // Public SOFA proxy metadata uses the same readable slash path syntax
    // as ordinary SOFA data links. Unlike ordinary BlockNode exports, SOFA
    // runtime proxies are saved only while their direction has a real link.
    static std::string qualified_sofa_data(
        sofaplugin::SofaRoot* root, sofaplugin::AssistSofaParamsWrapper* wrapper) {
        if (!root || !wrapper || !wrapper->getData()) return {};
        auto* data = wrapper->getData();
        std::string qualified;
        auto walk = [&](auto&& self, sofa::simulation::Node* node,
                        const std::string& prefix) -> bool {
            if (!node) return false;
            if (node->findData(data->getName()) == data) {
                qualified = prefix + "/" + data->getName();
                return true;
            }
            for (const auto& object : node->object) {
                if (object && object->findData(data->getName()) == data) {
                    qualified = prefix + "/" + object->getName() + "." + data->getName();
                    return true;
                }
            }
            for (const auto& child : node->child) {
                if (child && self(self, child.get(), prefix + "/" + child->getName()))
                    return true;
            }
            return false;
        };
        walk(walk, root->getSofaObject(), "");
        return qualified; // DSL writer prefixes '.' => "./Node/Object.data"
    }

    // A TS scene cannot encode a proxy marker inside the opaque @xml[] body.
    // Its public SofaRoot interface is represented by a qualified AST route
    // after that XML section; the DSL writer owns its concrete spelling.
    static void save_sofa_proxy(
        sofaplugin::SofaRoot* root, AstNodeElement* ast,
        core::BaseProxy* proxy, bool input) {
        if (!root || !ast || !proxy ||
            !is_serializable_proxy_name(proxy->getName()))
            return;
        auto* wrapper = dynamic_cast<sofaplugin::AssistSofaParamsWrapper*>(
            proxy->getConnectable());
        std::string attributeName = qualified_sofa_data(root, wrapper);
        if (attributeName.empty()) {
            auto* owner = dynamic_cast<sofaplugin::AssistSofaObjectWrapper*>(
                proxy->getConnectable()->getConnectableOwner());
            if (owner) {
                auto walk = [&](auto&& self, sofa::simulation::Node* node,
                                const std::string& prefix) -> bool {
                    if (!node) return false;
                    for (const auto& object : node->object) {
                        if (object && object.get() == owner->getSofa()) {
                            attributeName = prefix + "/" + object->getName() + "." +
                                            proxy->getConnectable()->getName();
                            return true;
                        }
                    }
                    for (const auto& child : node->child)
                        if (child && self(self, child.get(), prefix + "/" + child->getName()))
                            return true;
                    return false;
                };
                walk(walk, root->getSofaObject(), "");
            }
        }
        if (attributeName.empty()) return;
        auto attr = ast->getAttribute(attributeName);
        if (!attr) {
            attr = AstAttribute::create(attributeName);
            ast->addAttribute(attr);
        }
        if (input) attr->setInProxyExport(proxy->getName());
        else attr->setOutProxyExport(proxy->getName());
        attr->bind(wrapper);
    }

    bool save(sofaplugin::SofaRoot * node,AstElement * elmt) {
        AstNodeElement * root = elmt->as<AstNodeElement>();
        if (!root) return false;

        root->bind(node);

        // Runtime edits already reconcile SOFA's public interface. This final
        // idempotent pass also normalizes older imported files.
        node->synchronizeRuntimeSofaProxies();

//        root->getParent()->addNewLine();

        AST_ParamsContainer::save(node,root);
        AST_BaseLinkContainer::save(node,root);

        // Respect the existing SOFA save policy, including the green button:
        // keep the loaded text if present, ignore simulation-only updates,
        // and emit a new value only on an explicit user edit/force-save.
        for (const char* name : {"dt", "gravity"}) {
            if (root->getAttribute(name)) continue;
            if (auto* data = node->getSofaObject()->findData(name)) {
                auto* wrapped = sofaplugin::toAssistData(data);
                if (!wrapped) continue;
                auto attr = AstAttribute::create(name);
                if (AstSaveStatus::writeAstValue(wrapped, attr)) {
                    root->addAttribute(attr);
                    attr->bind(wrapped);
                }
            }
        }

        // Keep the public Assist connections only. Private SOFA data paths
        // belong to the existing @xml subtree, not to attributes of SofaRoot.
        for (auto* proxy : node->inputProxies()) {
            write_proxy_connection(node,root,proxy,true);
        }
        for (auto* proxy : node->outputProxies()) {
            // A SOFA output signal is the producer, not a recipient of its
            // external consumer's signal. The consumer serializes its own
            // incoming connection; writing the reverse here would make AST
            // attempt to connect SignalOut to an input on reload.
            if (dynamic_cast<core::BaseSignalOut*>(proxy->getConnectable()))
                continue;
            write_proxy_connection(node,root,proxy,true);
        }
        for (auto* mux : node->inputLinkMultiplex()) write_mplex_connection(node,root,mux,true);
        for (auto* mux : node->inputSignalMultiplex()) write_mplex_connection(node,root,mux,true);
        for (auto* mux : node->outputLinkMultiplex()) write_mplex_connection(node,root,mux,true);
        for (auto* mux : node->outputSignalMultiplex()) write_mplex_connection(node,root,mux,true);

        // SofaRoot is a BlockNode too: persist its runtime-created Assist
        // child data exports separately from the native @xml subtree.
        AST_BlockNode::save_dynamic_data_exports(node,root);
        AST_BlockNode::save_parent_proxy_exports(node,root);

        auto section = AstSectionElement::create();
        section->bind(node);
        section->setParser("xml");
        save_child_nodes(node->getSofaObject(),section.get());

        // Retain both representations of each runtime export in the
        // format-neutral AST. XML will use the marker on the SOFA Data;
        // TS will use the qualified route following its @xml section.
        {
            const auto sortedProxies = [&](const auto& range) {
                std::vector<core::BaseProxy*> proxies;
                for (auto* proxy : range)
                    if (proxy) proxies.push_back(proxy);
                std::sort(proxies.begin(), proxies.end(), [&](auto* lhs, auto* rhs) {
                    const auto route = [&](core::BaseProxy* proxy) {
                        auto* wrapper = dynamic_cast<sofaplugin::AssistSofaParamsWrapper*>(
                            proxy->getConnectable());
                        return std::pair{
                            qualified_sofa_data(node, wrapper),
                            std::string(proxy->getName())};
                    };
                    return route(lhs) < route(rhs);
                });
                return proxies;
            };
            const auto markProxy = [&](core::BaseProxy* proxy, bool input) {
                if (!proxy ||
                    !is_serializable_proxy_name(proxy->getName()))
                    return;
                save_sofa_proxy(node, root, proxy, input);
                auto* endpoint = proxy->getConnectable();
                auto* owner = dynamic_cast<sofaplugin::AssistSofaObjectWrapper*>(
                    endpoint->getConnectableOwner());
                if (!owner) return;
                const auto mark = [&](auto&& self, AstElement* element) -> bool {
                    if (!element) return false;
                    if (auto* object = element->is<AstNodeElement>();
                        object && object->getBind() == owner) {
                        auto attr = object->getAttribute(endpoint->getName());
                        if (!attr) {
                            attr = AstAttribute::create(endpoint->getName());
                            object->addAttribute(attr);
                        }
                        if (input) attr->setInProxyExport(proxy->getName());
                        else attr->setOutProxyExport(proxy->getName());
                        attr->bind(endpoint);
                        return true;
                    }
                    if (auto* nested = element->is<AstSectionElement>())
                        for (const auto& child : nested->getChilds())
                            if (self(self, child.get())) return true;
                    if (auto* nested = element->is<AstNodeElement>())
                        for (const auto& child : nested->getSections())
                            if (self(self, child.get())) return true;
                    return false;
                };
                mark(mark, section.get());
            };
            for (auto* proxy : sortedProxies(node->inputProxies())) markProxy(proxy, true);
            for (auto* proxy : sortedProxies(node->outputProxies())) markProxy(proxy, false);
        }

        // @xml belongs to SofaRoot, not to the incremental-save mechanism.
        // Keep it active on every save. In particular, never turn a missing
        // runtime component into the deletion of the user's original XML.
        const auto& originals = node->originalSofaXmlSources();
        if (section->getChilds().empty() && !originals.empty()) {
            for (const std::string& source : originals) {
                auto preserved = AstSectionElement::create();
                preserved->bind(node);
                preserved->setParser("xml");
                preserved->setSourceText(source);
                root->addSection(preserved);
            }
        } else {
            // Use the exact source on a no-change save, with or without
            // incremental AST. The XML DSL writer will serialize live changes.
            if (originals.size() == 1)
                section->setSourceText(originals.front());
            root->addSection(section);
        }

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
        while (!p.empty() && (p[0] == '/' || p[0] == '.' || p[0] == '@'))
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
                // Resolve a native SOFA Data without requiring a specialized
                // per-object AST factory or a public proxy. Legacy connections
                // and read-only shared-memory lookups both need this path.
                if (rest.find_first_of("./") == std::string::npos)
                    if (auto* data = obj[i]->findData(rest))
                        if (auto* wrapped = sofaplugin::toAssistData(data))
                            return wrapped;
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

        // Legacy TS links sometimes include the already-open SOFA document
        // root in their path (e.g. root/BodyA/mstateA.position). Try the
        // ordinary hierarchy first so a real child named "root" still wins.
        // Only if no component matched, drop the redundant root prefix.
        const auto fallback = sofa_data_path::stripLegacyRootPrefix(
            p, node->getName());
        if (fallback != p)
            return get_connectable_sofa_node(node, {"", fallback});

        return NULL;
    }

    static core::BaseConnectable* get_connectable_sofa_root(sofaplugin::SofaRoot* root, const AstConnectionPath & path) {
        // A SOFA Data may link to a sibling ASSIST block in the parent scene.
        if (!path.path_node.empty())
            if (auto* parent = root->getParent())
                if (auto* sibling = AstGetConnectableFactory::invoke(parent, path))
                    return sibling;
        // The public name of a block pin is its proxy alias, not necessarily
        // the name of the wrapped connectable.
        if (path.node_attribute.find_first_of("./") == std::string::npos) {
            for (auto* proxy : root->inputProxies())
                if (path.node_attribute == proxy->getName())
                    return proxy->getConnectable();
            for (auto* proxy : root->outputProxies())
                if (path.node_attribute == proxy->getName())
                    return proxy->getConnectable();
        }
        // TEMPORARY LEGACY READ-ONLY COMPATIBILITY (2026 scene migration):
        // Old links may address "SofaRoot.Node/Object.data" instead of the
        // public proxy alias. Do NOT export here: this factory is also used by
        // shared memory and other clients that deliberately access private
        // SOFA Data. The normal AST connection path validator (or the save-time
        // normalizer above) creates the public boundary *only for linked data*.
        // When every legacy scene has been migrated, this deep-path fallback
        // can be removed independently from the canonical sofa__ reader.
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

    static bool save_assist_sofa_context(sofaplugin::AssistSofaContext* ctx,
                                         AstElement* element) {
        // A hybrid context is both an ASSIST task and a SOFA scene. The
        // old BaseNode-only serializer lost its SOFA XML and proxy routes.
        if (!save(static_cast<sofaplugin::SofaRoot*>(ctx), element)) return false;
        if (auto* node = element->as<AstNodeElement>())
            AST_BaseNode::save_template_namespace(ctx, node);
        if (auto* tasks = dynamic_cast<core::TaskContainer*>(ctx))
            AST_TaskContainer::save(tasks, element);
        return true;
    }

    static bool load_assist_sofa_context(sofaplugin::AssistSofaContext* ctx,
                                         AstElement* element) {
        if (!load(static_cast<sofaplugin::SofaRoot*>(ctx), element)) return false;
        if (auto* tasks = dynamic_cast<core::TaskContainer*>(ctx))
            return AST_TaskContainer::load(tasks, element);
        return true;
    }

    static const bool pluginRegistered = [] {         AstLoadFactory::add<sofaplugin::SofaRoot>(&load);
        AstSaveFactory::add<sofaplugin::SofaRoot>(&save);
        // Persist both the SOFA subtree and the ASSIST task wiring.
        AstLoadFactory::add<sofaplugin::AssistSofaContext>(&load_assist_sofa_context);
        AstSaveFactory::add<sofaplugin::AssistSofaContext>(&save_assist_sofa_context);

        AstGetConnectableFactory::add<sofa::core::objectmodel::BaseComponent>(&get_connectable_sofa_object);
        AstGetConnectableFactory::add<sofaplugin::SofaRoot>(&get_connectable_sofa_root);
        AstGetConnectableFactory::add<sofa::simulation::Node>(&get_connectable_sofa_node);
        AstGetConnectableFactory::add<sofaplugin::AssistSofaContext>(&get_connectable_AssistSofaContext);         return true;     }();

}

}
