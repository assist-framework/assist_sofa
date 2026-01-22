import assist_blender
import bpy

assist_blender.init(bpy)


A = assist_blender.create_object("Armadillo")

#A.read_positions("SofaRoot0.DeformArmadillo1.Surf.ms.position")
A.sync_positions("SofaRoot0.DeformArmadillo1.Surf.ms.position",25)
A.read_triangles("SofaRoot0.DeformArmadillo1.Surf.Container.triangles")

P = assist_blender.create_object("Plane")
P.read_positions("SofaRoot0.Floor.CubeTopology0.position")
P.read_quads("SofaRoot0.Floor.CubeTopology0.quads")


assist_blender.update(25)
