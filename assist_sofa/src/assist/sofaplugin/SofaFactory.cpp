#include <assist/sofaplugin/SofaFactory.h>
#include <sofa/core/ObjectFactory.h>
#include <sofa/core/objectmodel/BaseObjectDescription.h>

#include <assist/sofaplugin/SofaRoot.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/AssistSofaNode.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>

//////////////////////////////////////////////////////
/////Evil hack to access private members            //
/////Redefine all the private members as public !!! //
//////////////////////////////////////////////////////
#define private public
#define protected public

#include <sofa/component/statecontainer/MechanicalObject.h>

#undef protected
#undef private

namespace assist::sofaplugin {

static std::unordered_map<sofa::core::objectmodel::BaseObject *,std::shared_ptr<AssistSofaObjectWrapper>> s_objects_wrapper;
static std::unordered_map<sofa::core::objectmodel::BaseData *,std::shared_ptr<AssistSofaParamsWrapper>> s_data_wrapper;
static std::unordered_map<sofa::simulation::Node *,std::shared_ptr<AssistSofaNodeWrapper>> s_nodes_wrapper;

Iterable<SofaEntry > SofaEntry::getSofaEntries() {
    std::vector<sofa::core::ObjectFactory::ClassEntry::SPtr> sofa_raw;
    sofa::core::ObjectFactory::getInstance()->getAllEntries(sofa_raw);

    std::vector<sofaplugin::SofaEntry> sofa_entries;
    for (auto r : sofa_raw) {
        for (auto m : r->creatorMap) {
            sofa_entries.push_back(sofaplugin::SofaEntry(m.second,
                                                         r->className,
                                                         core::helper::NameDecoder::decodeTemplateName(m.second->type())));
        }
    }

    return assist::core::makeContainerIterable<SofaEntry>(std::move(sofa_entries));
}

AssistSofaObjectWrapper * toAssistObject(sofa::core::objectmodel::BaseObject * obj) {
    if (obj == NULL) return NULL;

    auto res = dynamic_cast<AssistSofaObjectWrapper *>(obj);
    if (res) return res;

    auto it = s_objects_wrapper.find(obj);
    if (it != s_objects_wrapper.cend()) return it->second.get();


    auto assist_sofa = SofaWrapperFactory::invoke(obj);
    if (! assist_sofa) return NULL;

    s_objects_wrapper[obj] = std::shared_ptr<AssistSofaObjectWrapper>(assist_sofa);
    return assist_sofa;
}

AssistSofaParamsWrapper * toAssistData(sofa::core::objectmodel::BaseData * data) {
    for (auto it=data->getOutputs().cbegin();it!=data->getOutputs().cend();it++) {
        if (auto res = dynamic_cast<AssistSofaParamsWrapper*>(*it)) {
            return res;
        }
    }

    auto owner = data->getOwner();
    if (!owner) {
        std::cerr << "AssistSofaParamsWrapper::owner is null" << std::endl;
        return NULL;
    }

    if (auto base = dynamic_cast<sofa::core::objectmodel::BaseObject*>(owner)) {
        auto assist = toAssistObject(base);
        if (!assist) {
            std::cerr << "toAssistObject base is null" << std::endl;
            return NULL;
        }

        return new AssistSofaParamsWrapper(assist,data);
    } else if(auto node = dynamic_cast<sofa::simulation::Node*>(owner)) {
        auto assist = toAssistNode(node);
        if (!assist) {
            std::cerr << "toAssistObject node is null" << std::endl;
            return NULL;
        }

        return new AssistSofaParamsWrapper(assist,data);
    }

    std::cerr << "AssistSofaParamsWrapper::base is null : " << core::helper::NameDecoder::decodeFullName(typeid(*owner)) << std::endl;
    return NULL;

}

AssistSofaNodeWrapper * toAssistNode(sofa::simulation::Node * obj) {
    if (auto w = dynamic_cast<SofaRoot*>(obj)) return w;
    if (auto w = dynamic_cast<AssistSofaNodeWrapper*>(obj)) return w;

    auto it = s_nodes_wrapper.find(obj);
    if (it == s_nodes_wrapper.cend()) {
        std::shared_ptr<AssistSofaNodeWrapper> res(new AssistSofaNode(obj));
        s_nodes_wrapper[obj] = res;
        return res.get();
    }
    return it->second.get();
}


class DefaultSofaObject : public AssistSofaObjectWrapper {
public:

    DefaultSofaObject(sofa::core::objectmodel::BaseObject * obj)
    : AssistSofaObjectWrapper()
    , m_sofa_object(obj) {}

    sofa::core::objectmodel::BaseObject * getSofa() const override { return m_sofa_object; }

    std::string getClassName() const override { return m_sofa_object->getClassName(); }

    Iterable<core::BaseConnectable> getSofaConnectable() const override {
        return core::makeFilterIterable<core::BaseConnectable>(getSofa()->getDataFields(),[](sofa::core::objectmodel::BaseData* data) {
                            return sofaplugin::toAssistData(data);
                        });
    }

    void object_added_in_sofa() override {
        getSofa()->setName(assist::core::Context::getRootContext()->makeUniqueName(getClassName()));
    }

private:
    sofa::core::objectmodel::BaseObject * m_sofa_object;//do not increment counter of SPtr in sofa ==> everithing will be delete as soon as the sofa object disapears
};

template<class DataTypes>
class AssistMechanicalObject : public AssistSofaObjectWrapper {
public:

    AssistMechanicalObject(sofa::component::statecontainer::MechanicalObject<DataTypes> * obj)
    : AssistSofaObjectWrapper()
    , m_sofa_object(obj) {}

    sofa::core::objectmodel::BaseObject * getSofa() const override { return m_sofa_object; }

    std::string getClassName() const override { return m_sofa_object->getClassName(); }

//    core::BaseConnectable * getConnectable(const std::string & name) {
//        auto data = findSofaData(name);
//        if (data) return toAssistData(data);
//        return NULL;
//    }


    Iterable<core::BaseConnectable> getSofaConnectable() const override {
        auto res = core::makeMultiIterable<core::BaseConnectable>();

        res.addFilter(getSofa()->getDataFields(),[](sofa::core::objectmodel::BaseData* data) { return sofaplugin::toAssistData(data); });

        //                Data< VecCoord > x; ///< position coordinates of the degrees of freedom
        //                Data< VecDeriv > v; ///< velocity coordinates of the degrees of freedom
        //                Data< VecDeriv > f; ///< force vector of the degrees of freedom
        //                Data< VecCoord > x0; ///< rest position coordinates of the degrees of freedom

        //                Data< VecDeriv > externalForces; ///< externalForces vector of the degrees of freedom
        //                Data< VecDeriv > dx; ///< dx vector of the degrees of freedom
        //                Data< VecCoord > xfree; ///< free position coordinates of the degrees of freedom
        //                Data< VecDeriv > vfree; ///< free velocity coordinates of the degrees of freedom
        //                Data< MatrixDeriv > c; ///< constraints applied to the degrees of freedom
        //                Data< MatrixDeriv > m; ///< mappingJacobian applied to the degrees of freedom
        //                Data< VecCoord > reset_position; ///< reset position coordinates of the degrees of freedom
        //                Data< VecDeriv > reset_velocity; ///< reset velocity coordinates of the degrees of freedom

        res.addFilter(m_sofa_object->vectorsCoord,[this](auto* data) -> core::BaseConnectable *{
            if (data == NULL) return NULL;
            if (data == &m_sofa_object->x) return NULL;
            if (data == &m_sofa_object->x0) return NULL;
            if (data == &m_sofa_object->reset_position) return NULL;
            if (data == &m_sofa_object->xfree) return NULL;

            return sofaplugin::toAssistData(data);
        });

        res.addFilter(m_sofa_object->vectorsDeriv,[this](auto* data) -> core::BaseConnectable *{
            if (data == NULL) return NULL;
            if (data == &m_sofa_object->v) return NULL;
            if (data == &m_sofa_object->f) return NULL;

            return sofaplugin::toAssistData(data);
        });

        res.addFilter(m_sofa_object->vectorsMatrixDeriv,[this](auto* data) -> core::BaseConnectable *{
            if (data == NULL) return NULL;
            return sofaplugin::toAssistData(data);
        });

        return res;

//        return core::makeFilterIterable<core::BaseConnectable>(getSofa()->getDataFields(),[](sofa::core::objectmodel::BaseData* data) {
//                            return sofaplugin::toAssistData(data);
//                        });
    }

    void object_added_in_sofa() override {
        getSofa()->setName(assist::core::Context::getRootContext()->makeUniqueName(getClassName()));
    }

private:
    sofa::component::statecontainer::MechanicalObject<DataTypes> * m_sofa_object;
};

template<class DataTypes>
inline void add_state_wrapper() {
    SofaWrapperFactory::add<sofa::component::statecontainer::MechanicalObject<DataTypes> >(
                [](sofa::component::statecontainer::MechanicalObject<DataTypes> * obj) {
                    return new AssistMechanicalObject<DataTypes>(obj);
                }
    );
}

static void initSofaDefaultWrapper(void) __attribute__((constructor));
static void initSofaDefaultWrapper(void) {
    SofaWrapperFactory::add<sofa::core::objectmodel::BaseComponent>([](sofa::core::objectmodel::BaseComponent * obj) { return new DefaultSofaObject(obj); });


    add_state_wrapper<sofa::defaulttype::Vec3dTypes>();
    add_state_wrapper<sofa::defaulttype::Rigid3dTypes>();
}

}
