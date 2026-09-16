#pragma once

#include <assist/pylib/AssistPython.h>
#include <sofa/type/Vec.h>
#include <sofa/type/vector.h>
#include <sofa/defaulttype/RigidTypes.h>

namespace assist::pylib::binding {

template<class T, class = void>
struct scalar_type
{
    using type = T;
};

template<class T>
struct scalar_type<T, std::void_t<typename T::value_type>>
{
    using type = typename T::value_type;
};

struct RegisterSofaVecAdvanced {

    template<typename VEC>
    struct Converter  {
        using Value  = typename VEC::value_type;
        using Scalar = typename scalar_type<Value>::type;
        static constexpr bool is_scalar = std::is_same_v<Value, Scalar>;
        static constexpr unsigned sofa_size = is_scalar ? 1 : sizeof(Value) / sizeof(Scalar);
        static_assert(std::is_trivially_copyable_v<Value>,"Value must be trivially copyable");

        static bool fromNumPy(PyArrayObject* array, VEC* vec) {
            _import_array();

            if (!array || !vec)
                return false;

            NPY_TYPES type =
                    (NPY_TYPES)PyArray_TYPE(array);

            if (type != AssistPythonType::getNpyType<Scalar>())
            {
                std::stringstream err;
                err << "Incompatible numpy scalar type for container "
                    << core::helper::NameDecoder::decodeFullName(typeid(VEC))
                    << ". Expected scalar type "
                    << core::helper::NameDecoder::decodeFullName(typeid(Scalar))
                    << ".";

                PyErr_SetString(PyExc_TypeError, err.str().c_str());
                return false;
            }

            int ndim = PyArray_NDIM(array);

            if (ndim < 1 || ndim > 2) {
                std::stringstream err;
                err << "Unsupported numpy array dimension ("
                    << ndim
                    << "). Expected a 1D or 2D array.";

                PyErr_SetString(PyExc_TypeError, err.str().c_str());
                return false;
            }

            unsigned sizeX = (unsigned)PyArray_DIM(array, 0);
            unsigned sizeY = (ndim > 1) ? (unsigned)PyArray_DIM(array, 1) : 1;

            if (sizeY != sofa_size) {
                std::stringstream err;
                err << "Invalid numpy shape for "
                    << core::helper::NameDecoder::decodeFullName(typeid(VEC))
                    << ". Expected second dimension = "
                    << sofa_size
                    << ", got "
                    << sizeY
                    << ".";

                PyErr_SetString(PyExc_TypeError, err.str().c_str());
                return false;
            }

            vec->resize(sizeX);

            void* data = PyArray_DATA(array);

            memcpy(vec->data(),data,sizeX * sizeof(Value));

            return true;
        }

        static PyObject* toNumPy(const VEC* vec) {
            _import_array();

            if (!vec) {
                Py_RETURN_NONE;
                return NULL;
            }

            const int ND = is_scalar ? 1 : 2;

            npy_intp npysize[2] =
            {
                (npy_intp)vec->size(),
                (npy_intp)sofa_size
            };

            NPY_TYPES type = AssistPythonType::getNpyType<Scalar>();
            PyObject* obj = PyArray_SimpleNew(ND,npysize,type);

            void* data = PyArray_DATA((PyArrayObject*)obj);

            memcpy(data,vec->data(),vec->size() * sizeof(Value));

            return obj;
        }
    };

    template<typename VEC>
    RegisterSofaVecAdvanced& add()  {
        using Conv = Converter<VEC>;

        AssistPython::RegisterPyBinding binding;
        core::TypeConvFactory::RegisterConversion conv("SofaPythonConv");


        binding.add<VEC>("from_numpy","Copy data from a NumPy array into the vector",
        [](PyObject* self,PyObject* args,PyObject* /*kwds*/) -> PyObject* {
            _import_array();

            auto pargs = AssistPython::parseArguments<PyArrayObject>(args);
            if (!pargs->isValid()) return AssistPython::returnError(pargs->error());

            auto* vec = AssistPython::reinterpret_self<VEC>(self);
            if (!vec) return AssistPython::returnError("Invalid vector object");

            PyArrayObject* array = pargs->get<0>();
            if (!Conv::fromNumPy(array, vec)) return nullptr;

            return AssistPython::returnNone();
        });

        binding.add<VEC>("to_numpy","Convert the vector to a NumPy array",
        [](PyObject* self,PyObject* /*args*/,PyObject* /*kwds*/) -> PyObject* {
            auto* vec = AssistPython::reinterpret_self<VEC>(self);
            if (!vec) return AssistPython::returnError("Invalid vector object");
            return Conv::toNumPy(vec);
        });

        conv.add<VEC, PyObject*>([](const VEC* in, PyObject** out) {
            *out = Conv::toNumPy(in);
        });

        conv.add<PyObject*, VEC>([](PyObject* const * in, VEC* out) {
            if (!PyArray_Check(*in)) {
                PyErr_SetString(PyExc_TypeError,"Object is not a numpy array");
                return;
            }

            Conv::fromNumPy((PyArrayObject*)(*in),out);
        });

        return *this;
    }

    operator int() { return 0;
    }
};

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

}
