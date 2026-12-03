"""Import the first FBX, reimport its revision over the same package and inspect it."""
from pathlib import Path
import shutil
import os
import unreal as ue

root = Path(os.environ["PORT_IMPORT_TRIAL"]).resolve()
asset_path = "/Game/ImportTrial/SM_QuayMarker"
world = ue.EditorLoadingAndSavingUtils.new_blank_map(False)
ue.SystemLibrary.execute_console_command(world, "Interchange.FeatureFlags.Import.FBX 0")

def inspect(mesh, height):
    bounds = mesh.get_bounding_box()
    sizes = bounds.max - bounds.min
    names = [str(m.material_slot_name) for m in mesh.get_editor_property("static_materials")]
    geometry = mesh.get_editor_property("body_setup").get_editor_property("agg_geom")
    count = sum(len(geometry.get_editor_property(name)) for name in
                ("box_elems", "sphere_elems", "sphyl_elems", "convex_elems"))
    ue.log(f"PORT_IMPORT dimensions={sizes} slots={names} collision={count}")
    assert abs(sizes.z - height) < .3
    assert abs(sizes.x - 80) < .3 and abs(sizes.y - 40) < .3
    assert abs(bounds.min.z) < .3 and any("Marker_Ochre" in n for n in names)
    assert count > 0

def import_revision(number, height):
    dest = root / "SM_QuayMarker.fbx"
    shutil.copyfile(root / str(number) / dest.name, dest)
    task = ue.AssetImportTask()
    task.filename = str(dest)
    task.destination_path = "/Game/ImportTrial"
    task.automated = True
    task.replace_existing = True
    task.save = True
    options = ue.FbxImportUI()
    options.set_editor_property("automated_import_should_detect_type", False)
    options.mesh_type_to_import = ue.FBXImportType.FBXIT_STATIC_MESH
    options.import_as_skeletal = False
    options.import_materials = True
    options.import_textures = False
    options.static_mesh_import_data.combine_meshes = True
    options.static_mesh_import_data.auto_generate_collision = True
    task.options = options
    ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    mesh = ue.EditorAssetLibrary.load_asset(asset_path)
    assert mesh and task.imported_object_paths
    inspect(mesh, height)
    return mesh

if os.getenv("PORT_IMPORT_REOPEN") == "1":
    assert ue.EditorLoadingAndSavingUtils.load_map(ue.Paths.project_content_dir() + "ImportTrial/L_Marker.umap")
    inspect(ue.EditorAssetLibrary.load_asset(asset_path), 135)
    ue.log("PORT_IMPORT_REOPEN_PASS")
else:
    import_revision(1,100)
    mesh = import_revision(2,135)
    actor = ue.get_editor_subsystem(ue.EditorActorSubsystem).spawn_actor_from_class(
        ue.StaticMeshActor, ue.Vector(0,0,0))
    assert actor.static_mesh_component.set_static_mesh(mesh)
    assert ue.EditorLoadingAndSavingUtils.save_map(world,"/Game/ImportTrial/L_Marker")
    ue.log("PORT_IMPORT_REIMPORT_PASS")
