#include <assist/sofaplugin/AssistSofaConvFactory.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/type/Vec.h>
#include <sofa/type/Vec.h>
#include <sofa/type/vector.h>
#include <sofa/defaulttype/RigidTypes.h>
#include <assist/core/type/RigidTypes.h>

namespace assist::sofaplugin {


AssistSofaConvFactory * AssistSofaConvFactory::getFactory() {
    static AssistSofaConvFactory * s_factory = NULL;
    if (s_factory == NULL) s_factory = new AssistSofaConvFactory();
    return s_factory;
}

int reg = AssistSofaConvFactory::Register()
.add<bool,int>()//for debug
.add<assist::Vec3d,sofa::type::Vec3d>()
.add<std::vector<assist::Vec3d>,sofa::type::vector<sofa::type::Vec3d> >()
.add<std::vector<assist::Vec3u>,sofa::type::vector<sofa::type::Vec3u> >()
.add<std::vector<assist::Vec3u>,sofa::type::vector<sofa::topology::Triangle > >()
.add<std::vector<assist::Vec3u>,sofa::type::vector<sofa::type::fixed_array<unsigned int, 3> > > ()
.add<std::vector<assist::Rigid3d>,sofa::type::vector<sofa::defaulttype::Rigid3dTypes::Coord> >()

;

}
