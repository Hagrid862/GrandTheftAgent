import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from check_district_continuity import media_evidence


class DistrictAudioMode(unittest.TestCase):
    def test_requires_observed_realtime_audio(self):
        for backend, mode, accepted in (("CoreAudio", "Realtime", True),
                                        ("NonRealtime", "NonRealtime", False),
                                        ("NonRealtime", "Realtime", False),
                                        ("AudioUnit", "Deterministic", False),
                                        ("CoreAudio", None, False)):
            with self.subTest(backend=backend, mode=mode), tempfile.TemporaryDirectory() as temp:
                root = Path(temp)
                log = root / "game.log"
                text = f"LogAudioMixer: Display: Initializing audio mixer using platform API: '{backend}'\n"
                if mode:
                    text += f"LogAudio: Display: Audio device 1 render mode: {mode}\n"
                log.write_text(text)
                evidence = media_evidence(log, root, root, root, 0)
                self.assertEqual(evidence["audio_backend_observed"], backend)
                self.assertEqual(evidence["audio_mode_observed"], mode or "unknown")
                self.assertEqual(any("Expected realtime audio" in e for e in evidence["errors"]), not accepted)
