#pragma once

#include <assist/core/model/TaskNode.h>
#include <assist/core/model/TaskPolicy.h>
#include <assist/core/type/vector.h>
#include <assist/pylib/AssistPython.h>
#include <assist/blender/BlenderObject.h>
#include <sofa/gpu/cuda/CudaTypes.h>

namespace assist::blender {

template<>
inline PyObject * PositionToBlender<sofa::gpu::cuda::CudaVector<sofa::type::Vec3d>>::getAsPyObject(const sofa::gpu::cuda::CudaVector<sofa::type::Vec3d> & pos) {
    _import_array();
    const int ND{ 1 };
    npy_intp npysize = pos.size()*3;
    return PyArray_SimpleNewFromData(ND,&npysize,NPY_DOUBLE,(void*) pos.data());
}

template<>
inline PyObject * PositionToBlender<sofa::gpu::cuda::CudaVector<sofa::type::Vec3f>>::getAsPyObject(const sofa::gpu::cuda::CudaVector<sofa::type::Vec3f> & pos) {
    _import_array();
    const int ND{ 1 };
    npy_intp npysize = pos.size()*3;
    return PyArray_SimpleNewFromData(ND,&npysize,NPY_FLOAT,(void*) pos.data());
}

}
