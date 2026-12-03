"""Verify a raised ferry gate and its restoration in a disposable generated map."""
import os
import unreal as ue
path="/Game/Port/L_Quayside"
m=ue.EditorLoadingAndSavingUtils.load_map(ue.Paths.project_content_dir()+"Port/L_Quayside.umap")
assert m
api=ue.get_editor_subsystem(ue.EditorActorSubsystem)
gate,=[a for a in api.get_all_level_actors() if a.get_actor_label()=="Ferry gate lintel"]
pos=gate.get_actor_location()
mode=os.environ['PORT_GATE_TRIAL']
initial=842.5
if mode=='move':
    assert abs(pos.z-initial)<1
    pos.z+=120
    assert gate.set_actor_location(pos,False,False)
    assert ue.EditorLoadingAndSavingUtils.save_map(m,path)
else:
    expected=initial+(120 if mode=='changed' else 0)
    assert abs(pos.z-expected)<1
ue.log(f"PORT_GATE_TRIAL_PASS {mode} gate_z={gate.get_actor_location().z}")
