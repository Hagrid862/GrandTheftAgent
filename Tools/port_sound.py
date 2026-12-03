"""Generate the project's original van engine and boot-on-concrete sounds."""
from array import array
import math
from pathlib import Path
import random
import tempfile
import wave

RATE = 22050


def write_wav(path, samples):
    with wave.open(str(path), "wb") as stream:
        stream.setparams((1, 2, RATE, 0, "NONE", "not compressed"))
        stream.writeframes(array("h", (round(32767 * sample) for sample in samples)).tobytes())


def motor():
    # Integer cycles at each harmonic keep the running engine seamless.
    for i in range(RATE * 2):
        t = i / RATE
        piston = math.tau * 44 * t + .18 * math.sin(math.tau * 8 * t)
        exhaust = (.23 * math.sin(piston) + .09 * math.sin(2 * piston) +
                   .05 * math.sin(3 * piston) + .014 * math.sin(7 * piston))
        yield exhaust * (.90 + .10 * math.cos(math.tau * 11 * t))


def footstep():
    noise = random.Random(375)
    thud = 0
    for i in range(round(.19 * RATE)):
        t = i / RATE
        thud = .7 * thud + .3 * noise.uniform(-1, 1)
        attack = min(1, t / .006)
        heel = .52 * math.sin(math.tau * (91*t - 96*t*t)) * math.exp(-30*t)
        scuff = thud * (.4 * math.exp(-35*t) + .18 * math.exp(-85*abs(t-.054)))
        yield attack * (heel + scuff)


def import_sounds(ue, destination):
    with tempfile.TemporaryDirectory(prefix="port-audio-") as directory:
        for name, samples, looping in (("S_VanMotor", motor, True), ("S_Footstep", footstep, False)):
            wav = Path(directory) / (name + ".wav")
            write_wav(wav, samples())
            task = ue.AssetImportTask()
            task.set_editor_property("filename", str(wav))
            task.set_editor_property("destination_path", destination)
            task.set_editor_property("automated", True)
            task.set_editor_property("replace_existing", True)
            task.set_editor_property("save", True)
            ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
            sound = ue.EditorAssetLibrary.load_asset(destination + "/" + name)
            assert sound, name
            sound.set_editor_property("looping", looping)
            assert ue.EditorAssetLibrary.save_loaded_asset(sound, only_if_is_dirty=False)
