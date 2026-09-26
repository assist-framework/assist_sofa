#if defined(__clang__)
#pragma clang diagnostic ignored "-Wkeyword-macro"
#endif
#include <assist/sofaplugin/SofaFactory.h>
#include <sofa/core/ObjectFactory.h>
#include <sofa/core/objectmodel/BaseObjectDescription.h>

#include <assist/sofaplugin/SofaRoot.h>
#include <assist/sofaplugin/AssistSofaObject.h>
#include <assist/sofaplugin/AssistSofaNode.h>
#include <assist/sofaplugin/SofaParamsWrapper.h>
#include <sofa/defaulttype/RigidTypes.h>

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
    if (obj == NULL) return NULL;
    if (auto w = dynamic_cast<SofaRoot*>(obj)) return w;
    if (auto w = dynamic_cast<AssistSofaNodeWrapper*>(obj)) return w;

    auto it = s_nodes_wrapper.find(obj);
    if (it == s_nodes_wrapper.cend()) {
        std::shared_ptr<AssistSofaNodeWrapper> res(new SofaNodeWrapper(obj));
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
        getSofa()->setName(assist::core::RootContext::getRootContext()->makeUniqueName(getClassName()));
    }

private:
    sofa::core::objectmodel::BaseObject * m_sofa_object;//do not increment counter of SPtr in sofa ==> everithing will be delete as soon as the sofa object disapears
};

template<class Real, class T>
class SofaLiveReadVecAccessor final : public core::ReadVecAccessor<Real> {
public:
    using Vec = sofa::type::vector<T>;

    explicit SofaLiveReadVecAccessor(sofa::core::objectmodel::Data<Vec> * data) : m_data(data) {}

    unsigned size() const override { return m_data->getValue().size(); }
    unsigned value_size() const override { return sizeof(T)/sizeof(Real); }
    unsigned raw_size() const override { return m_data->getValue().size()*sizeof(T); }
    const std::type_info * getValTypeInfo() const override { return &typeid(T); }
    const std::type_info * getVecTypeInfo() const override { return &typeid(Vec); }
    const Real * data() const override { return reinterpret_cast<const Real*>(m_data->getValue().data()); }
    const Real * get(unsigned i) const override { return reinterpret_cast<const Real*>(&m_data->getValue()[i]); }
    void update() override {}

private:
    sofa::core::objectmodel::Data<Vec> * m_data;
};

template<class Real, class T>
std::shared_ptr<core::BaseReadVecAccessor> read_cpu_data_vec(sofa::core::objectmodel::Data<sofa::type::vector<T> > * vec) {
    return std::make_shared<SofaLiveReadVecAccessor<Real,T>>(vec);
}

template<class Real, class T>
std::shared_ptr<core::BaseWriteVecAccessor> write_cpu_data_vec(sofa::core::objectmodel::Data<sofa::type::vector<T> > * vec) {
    return std::shared_ptr<core::BaseWriteVecAccessor>(new core::TWriteVecAccessor<Real, sofa::type::vector<T> >(vec->beginEdit()));
}

static void initSofaDefaultWrapper(void) __attribute__((constructor));
static void initSofaDefaultWrapper(void) {
    SofaWrapperFactory::add<sofa::core::objectmodel::BaseComponent>([](sofa::core::objectmodel::BaseComponent * obj) { return new DefaultSofaObject(obj); });

    SofaReadDataVecFactory::add<sofa::core::objectmodel::Data<sofa::type::vector<sofa::defaulttype::Rigid3dTypes::Coord> > >(&read_cpu_data_vec<double,sofa::defaulttype::Rigid3dTypes::Coord>);
    SofaReadDataVecFactory::add<sofa::core::objectmodel::Data<sofa::type::vector<sofa::defaulttype::Rigid3dTypes::Deriv> > >(&read_cpu_data_vec<double,sofa::defaulttype::Rigid3dTypes::Deriv>);

    SofaWriteDataVecFactory::add<sofa::core::objectmodel::Data<sofa::type::vector<sofa::defaulttype::Rigid3dTypes::Coord> > >(&write_cpu_data_vec<double,sofa::defaulttype::Rigid3dTypes::Coord>);
    SofaWriteDataVecFactory::add<sofa::core::objectmodel::Data<sofa::type::vector<sofa::defaulttype::Rigid3dTypes::Deriv> > >(&write_cpu_data_vec<double,sofa::defaulttype::Rigid3dTypes::Deriv>);

    SofaReadDataVecFactory::add<sofa::core::objectmodel::Data<sofa::type::vector<sofa::type::Vec3d> > >(&read_cpu_data_vec<double,sofa::type::Vec3d>);
    SofaReadDataVecFactory::add<sofa::core::objectmodel::Data<sofa::type::vector<sofa::type::Vec3f> > >(&read_cpu_data_vec<float,sofa::type::Vec3f>);

    SofaWriteDataVecFactory::add<sofa::core::objectmodel::Data<sofa::type::vector<sofa::type::Vec3d> > >(&write_cpu_data_vec<double,sofa::type::Vec3d>);
    SofaWriteDataVecFactory::add<sofa::core::objectmodel::Data<sofa::type::vector<sofa::type::Vec3f> > >(&write_cpu_data_vec<float,sofa::type::Vec3f>);
}

}
