#include <assist/pylib/AssistPython.h>
#include <sofa/type/Vec.h>
#include <sofa/type/vector.h>
#include <sofa/defaulttype/RigidTypes.h>

namespace assist::pylib::binding {

struct RegisterSofaVecAdvanced {

    template<typename T>
    RegisterSofaVecAdvanced & add() {

        AssistPython::RegisterPyBinding()
        .add<std::vector<T>>("from_numpy_sofa_vec", "Convert from Numpy",
        [] (PyObject * self, PyObject * args,PyObject * /*kwds*/) -> PyObject * {
            _import_array();
            auto pargs = AssistPython::parseArguments<PyArrayObject>(args);
            if (!pargs->isValid()) return AssistPython::returnError(pargs->error());

            PyArrayObject * array = pargs->get<0>();

            //normally double
            NPY_TYPES type = (NPY_TYPES) PyArray_TYPE(array);

            if (type != AssistPythonType::getNpyType<typename T::value_type>()) {
                std::stringstream err;
                err << "Type " << type << " is incompatible with the vector" << core::helper::NameDecoder::decodeFullName(typeid(T));
                return AssistPython::returnError(err.str());
            }

            sofa::type::vector<T> * vec = AssistPython::reinterpret_self<sofa::type::vector<T>>(self);
            if (vec==NULL) return AssistPython::returnError("The calling object is not a vec<T>");

//            unsigned sizeX = PyArray_DIM(array, 0);
//            unsigned sizeY = PyArray_DIM(array, 1);
//            unsigned totalSize = PyArray_SIZE(array);
//            vec->resize(totalSize);
//            constexpr unsigned sofa_size = sizeof(T) / sizeof(typename T::value_type);
//            std::cout << "T name: " << typeid(T).name() << std::endl;   //Vec3d
//            std::cout << "T size: " << sizeof(T) << std::endl;          //24
//            std::cout << "T::value_type size: " << sizeof(typename T::value_type) << std::endl; //8
//            std::cout << "sofa_size size: " << sofa_size << std::endl; //3
//            std::cout << "totalSize size: " << totalSize << std::endl;

            vec->resize(1);
            void * data = PyArray_DATA(array);

            memcpy(vec->data(),data,sizeof(T));

            return AssistPython::makePyPtr(vec);
        });

        AssistPython::RegisterPyBinding()
        .add<std::vector<T> >("from_numpy", "Get an object from the graph",
        [] (PyObject * self, PyObject * args,PyObject * /*kwds*/) -> PyObject * {
            _import_array();

            auto pargs = AssistPython::parseArguments<PyArrayObject>(args);
            if (!pargs->isValid()) return AssistPython::returnError(pargs->error());

            PyArrayObject * array = pargs->get<0>();

            NPY_TYPES type = (NPY_TYPES) PyArray_TYPE(array);
            if (type != AssistPythonType::getNpyType<typename T::value_type>()) {
                std::stringstream err;
                err << "Type " << type << " is incompatible with the vector" << core::helper::NameDecoder::decodeFullName(typeid(T));
                return AssistPython::returnError(err.str());
            }

            std::vector<T> * vec = AssistPython::reinterpret_self<std::vector<T>>(self);
            if (vec==NULL) return AssistPython::returnError("The calling object is not a vec<T>");


            unsigned sizeX = PyArray_DIM(array, 0);
            unsigned sizeY = PyArray_DIM(array, 1);

            constexpr unsigned sofa_size = sizeof(T) / sizeof(typename T::value_type);

            if (sofa_size != sizeY) {
                std::stringstream err;
                err << "Incompatible dimensions: sofa_size=" << sofa_size << " python_size=" << sizeY;
                return AssistPython::returnError(err.str());
            }

            vec->resize(sizeX);

            void * data = PyArray_DATA(array);

            memcpy(vec->data(),data,sizeX*sizeof(T));

            return AssistPython::returnNone();
        });

        AssistPython::RegisterPyBinding()
        .add<std::vector<T> >("to_numpy", "Get an object from the graph",
        [] (PyObject * self, PyObject * /*args*/,PyObject * /*kwds*/) -> PyObject * {
            _import_array();

            std::vector<T> * vec = AssistPython::reinterpret_self<std::vector<T>>(self);
            if (vec==NULL) return AssistPython::returnError("The calling object is not a vec<T>");

            constexpr unsigned sofa_size = sizeof(T) / sizeof(typename T::value_type);

            const int ND{ 2 };
            npy_intp npysize[2] = {(npy_intp) vec->size() , (npy_intp) sofa_size };

            NPY_TYPES type = AssistPythonType::getNpyType<typename T::value_type>();

            PyObject * obj = PyArray_SimpleNew(ND,npysize,type);
            void * data = PyArray_DATA((PyArrayObject*) obj);

            memcpy(data,vec->data(),vec->size()*sizeof(T));

            return obj;
        });

        return *this;
    }

    operator int() { return 0; }
};


int reg_sofa_vec_advanced = RegisterSofaVecAdvanced()
.add<sofa::defaulttype::Rigid3dTypes::Coord>()
.add<sofa::defaulttype::Rigid3dTypes::Deriv>()
.add<sofa::type::Vec3>();

//.add<sofa::type::vector<sofa::type::Vec3d>>();

struct RegisterSofaTypeAdvanced {

    template<typename T>
    RegisterSofaTypeAdvanced & add() {
        AssistPython::RegisterPyBinding()
        .add<T>("to_tuple", "Get an object from the graph",
        [] (PyObject * self, PyObject * /*args*/,PyObject * /*kwds*/) -> PyObject * {
            T * data = AssistPython::reinterpret_self<T>(self);
            if (data==NULL) return AssistPython::returnError("The calling object is not a vec<T>");

            std::string parse;
            constexpr unsigned sofa_size = sizeof(T) / sizeof(typename T::value_type);

            for (unsigned i=0;i<sofa_size;i++) {
                parse += AssistPythonType::getNpyChar<typename T::value_type>();
            }

            return Py_BuildValue(parse.c_str(),(*data)[0],(*data)[1],(*data)[2]);
        });

        AssistPython::RegisterPyBinding()
        .add<T>("from_numpy_single", "Get an object from the graph",
        [] (PyObject * self, PyObject * args,PyObject * /*kwds*/) -> PyObject * {
            _import_array();

            auto pargs = AssistPython::parseArguments<PyArrayObject>(args);
            if (!pargs->isValid()) return AssistPython::returnError(pargs->error());

            PyArrayObject * array = pargs->get<0>();

            NPY_TYPES type = (NPY_TYPES) PyArray_TYPE(array);
            if (type != AssistPythonType::getNpyType<typename T::value_type>()) {
                std::stringstream err;
                err << "Type " << type << " is incompatible with the vector" << core::helper::NameDecoder::decodeFullName(typeid(T));
                return AssistPython::returnError(err.str());
            }

            T * vec = AssistPython::reinterpret_self<T>(self);
            if (vec==NULL) return AssistPython::returnError("The calling object is not a <T>");


            unsigned sizeX = PyArray_DIM(array, 0);
            unsigned sizeY = PyArray_DIM(array, 1);

//            std::cout << "sizeX:" << sizeX << std::endl;
//            std::cout << "sizeY:" << sizeY << std::endl;
//            std::cout << "sizeT:" << sizeof(T) << std::endl;

           constexpr unsigned sofa_size = sizeof(T) / sizeof(typename T::value_type);

            if (sofa_size != sizeX) {
                std::stringstream err;
                err << "Incompatible dimensions: sofa_size=" << sofa_size << " python_size=" << sizeY;
                return AssistPython::returnError(err.str());
            }


            void * data = PyArray_DATA(array);

            memcpy(vec,data,sizeof(T));

            return AssistPython::makePyPtr(vec);
        });

        return *this;
    }

    operator int() { return 0; }
};


int reg_sofa_type_advanced = RegisterSofaTypeAdvanced()
.add<sofa::defaulttype::Rigid3dTypes::Deriv>()
.add<sofa::defaulttype::Rigid3dTypes::Coord>()
.add<sofa::type::Vec6>()
.add<sofa::type::Vec3>()
.add<sofa::type::Vec3i>();

}
