"""Move one landmark in a generated district. The build driver restores both files."""
import os
import unreal as ue

zone = os.environ["PORT_DISTRICT_TRIAL"]
map_name, landmark = {
    "port": ("L_Quayside", "Ferry gate lintel"),
    "grobla": ("L_Grobla", "Basia door B14"),
}[zone]
package = "/Game/Port/" + map_name
filename = ue.Paths.project_content_dir() + "Port/" + map_name + ".umap"
editor = ue.get_editor_subsystem(ue.EditorActorSubsystem)


def find():
    return next(actor for actor in editor.get_all_level_actors() if actor.get_actor_label() == landmark)


world = ue.EditorLoadingAndSavingUtils.load_map(filename)
actor = find()
before = actor.get_actor_location()
assert actor.set_actor_location(before + ue.Vector(0, 0, 60), False, False)
assert ue.EditorLoadingAndSavingUtils.save_map(world, package)
assert ue.EditorLoadingAndSavingUtils.load_map(filename)
assert abs(find().get_actor_location().z - before.z - 60) < .1
ue.log("DISTRICT_EDIT_VERIFIED")
