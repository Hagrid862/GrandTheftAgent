"""Generate two revisions of the original quay marker in Blender (metres)."""
from pathlib import Path
import sys
import bpy

out = Path(sys.argv[1]).resolve()
out.mkdir(parents=True, exist_ok=True)
for revision, height in enumerate([1.0, 1.35], 1):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.system = "METRIC"
    paint = bpy.data.materials.new("Marker_Ochre")
    paint.diffuse_color = (.80, .35, .08, 1)
    parts = []
    for name, pos, dimensions in [
        ("base", (0,0,.06), (.80,.40,.12)),
        ("post", (.18,0,(height+.12)/2), (.20,.18,height-.12)),
        ("cap", (.10,0,height-.06), (.38,.28,.12)),
    ]:
        bpy.ops.mesh.primitive_cube_add(size=1, location=pos)
        part = bpy.context.object
        part.name = name
        part.dimensions = dimensions
        bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
        part.data.materials.append(paint)
        parts.append(part)
    for part in parts:
        part.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    obj = bpy.context.object
    obj.name = "SM_QuayMarker"
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    dest = out / str(revision)
    dest.mkdir(exist_ok=True)
    bpy.ops.wm.save_as_mainfile(filepath=str(dest / "QuayMarker.blend"))
    bpy.ops.export_scene.fbx(filepath=str(dest / "SM_QuayMarker.fbx"), use_selection=True,
                             object_types={"MESH"}, axis_forward="-Y", axis_up="Z",
                             apply_unit_scale=True, bake_anim=False)
    print("MARKER_EXPORTED", revision, height)
