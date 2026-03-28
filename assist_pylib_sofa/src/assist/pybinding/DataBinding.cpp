#include <assist/core/model/Context.h>
#include <assist/pylib/AssistPython.h>
#include <sofa/core/objectmodel/BaseData.h>
#include <sofa/core/objectmodel/Data.h>

namespace assist::pylib::binding {


int bind_data = AssistPython::RegisterPyBinding()
.add<sofa::core::objectmodel::BaseData>("print", "Get an object from the graph",
[] (PyObject * self, PyObject * /*args*/,PyObject * /*kwds*/) -> PyObject * {
    sofa::core::objectmodel::BaseData * data = AssistPython::reinterpret_self<sofa::core::objectmodel::BaseData>(self);
    std::cout << data->getValueString() << std::endl;
    return AssistPython::returnNone();
});

struct RegisterSimpleDataCommand {

    template<class TDATA>
    RegisterSimpleDataCommand & add() {

        AssistPython::RegisterPyBinding()
        .add<sofa::core::objectmodel::Data<TDATA> >("get_value", "Get an object from the graph",
        [] (PyObject * self, PyObject * /*args*/,PyObject * /*kwds*/) -> PyObject * {
            sofa::core::objectmodel::Data<TDATA> * data = AssistPython::reinterpret_self<sofa::core::objectmodel::Data<TDATA> >(self);

            if (data == NULL) return AssistPython::returnError(std::string("Cannot cast the data as ") +
                                                       core::helper::NameDecoder::decodeFullName(typeid(TDATA)));

            return AssistPython::makePy(data->getValue());
        });

        AssistPython::RegisterPyBinding()
        .add<sofa::core::objectmodel::Data<TDATA> >("set_value", "Get an object from the graph",
        [] (PyObject * self, PyObject * args,PyObject * /*kwds*/) -> PyObject * {

            auto pargs = AssistPython::parseArguments<TDATA>(args);
            if (! pargs->isValid()) return AssistPython::returnError(pargs->error());

            TDATA * val = pargs->template get<0>();
            sofa::core::objectmodel::Data<TDATA> * data = AssistPython::reinterpret_self<sofa::core::objectmodel::Data<TDATA> >(self);
            data->setValue(*val);

            return AssistPython::returnNone();
        });

        return *this;
    }

    operator int() { return 0; }
};


int dataTypes = RegisterSimpleDataCommand()
.add<int>()
.add<unsigned>()
.add<bool>()
.add<double>()
.add<std::string>();





struct RegisterAdvancedDataCommand {

    template<class TDATA>
    RegisterAdvancedDataCommand & add() {

        AssistPython::RegisterPyBinding()
        .add<sofa::core::objectmodel::Data<TDATA> >("get_value", "Get an object from the graph",
        [] (PyObject * self, PyObject * /*args*/,PyObject * /*kwds*/) -> PyObject * {
            sofa::core::objectmodel::Data<TDATA> * data = AssistPython::reinterpret_self<sofa::core::objectmodel::Data<TDATA> >(self);

            if (data == NULL) return AssistPython::returnError(std::string("Cannot cast the data as ") +
                                                       core::helper::NameDecoder::decodeFullName(typeid(TDATA)));

            return AssistPython::makePyPtr(&data->getValue());
        });

        AssistPython::RegisterPyBinding()
        .add<sofa::core::objectmodel::Data<TDATA> >("set_value", "Get an object from the graph",
        [] (PyObject * self, PyObject * args,PyObject * /*kwds*/) -> PyObject * {

            auto pargs = AssistPython::parseArguments<TDATA>(args);
            if (! pargs->isValid()) return AssistPython::returnError(pargs->error());

            TDATA * val = pargs->template get<0>();
            sofa::core::objectmodel::Data<TDATA> * data = AssistPython::reinterpret_self<sofa::core::objectmodel::Data<TDATA> >(self);
            data->setValue(*val);

            return AssistPython::returnNone();
        });

        return *this;
    }

    operator int() { return 0; }
};

int dataTypes_advanced = RegisterAdvancedDataCommand()
.add<sofa::type::Vec3d>()
.add<sofa::type::Vec3f>()
.add<sofa::type::Vec3i>()
.add<sofa::type::Vec3u>()
.add<sofa::type::Vec6d>()
.add<sofa::type::Vec6f>()
.add<sofa::defaulttype::Rigid3dTypes::Coord>()
.add<sofa::defaulttype::Rigid3fTypes::Coord>()
.add<sofa::defaulttype::Rigid3dTypes::Deriv>()
.add<sofa::defaulttype::Rigid3fTypes::Deriv>()
.add<sofa::type::vector<double>>()
.add<sofa::type::vector<float>>()
.add<sofa::type::vector<unsigned>>()
.add<sofa::type::vector<int>>()
.add<sofa::type::vector<sofa::type::Vec3f>>()
.add<sofa::type::vector<sofa::type::Vec3d>>()
.add<sofa::type::vector<sofa::type::Vec3i>>()
.add<sofa::type::vector<sofa::type::Vec3u> >()
.add<sofa::type::vector<sofa::type::Vec6d> >()
.add<sofa::type::vector<sofa::type::Vec6f> >()
.add<sofa::type::vector<sofa::defaulttype::Rigid3dTypes::Coord> >()
.add<sofa::type::vector<sofa::defaulttype::Rigid3dTypes::Deriv> >()
.add<sofa::type::vector<sofa::defaulttype::Rigid3fTypes::Coord> >()
.add<sofa::type::vector<sofa::defaulttype::Rigid3fTypes::Deriv> >()
;

}
