#include <assist/core/ObjectFactory.h>
#include <assist/blender/BlenderObject.h>
#include <sofa/topology/Triangle.h>
#include <sofa/topology/Quad.h>
#include <sofa/type/vector.h>


namespace assist::blender {

int BlenderSofaClass = core::RegisterObject("Blender")
.add_task<BlenderObject<sofa::type::vector<sofa::type::Vec3d>,sofa::type::vector<sofa::topology::Triangle> > >()
.add_task<BlenderObject<sofa::type::vector<sofa::type::Vec3f>,sofa::type::vector<sofa::topology::Triangle> > >()

.add_task<BlenderObject<sofa::type::vector<sofa::type::Vec3d>,sofa::type::vector<sofa::topology::Quad> > >()
.add_task<BlenderObject<sofa::type::vector<sofa::type::Vec3f>,sofa::type::vector<sofa::topology::Quad> > >()

.add_task<BlenderObject<sofa::type::vector<sofa::type::Vec3d>,sofa::type::vector<sofa::type::fixed_array<unsigned,4> > > >()
.add_task<BlenderObject<sofa::type::vector<sofa::type::Vec3f>,sofa::type::vector<sofa::type::fixed_array<unsigned,4> > > >()

.add_task<BlenderObject<sofa::type::vector<sofa::type::Vec3d>,sofa::type::vector<sofa::type::fixed_array<unsigned,3> > > >()
.add_task<BlenderObject<sofa::type::vector<sofa::type::Vec3f>,sofa::type::vector<sofa::type::fixed_array<unsigned,3> > > >();



}
