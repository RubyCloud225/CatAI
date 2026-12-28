"""Offline fixtures only. No Google credentials or live gateway."""
import datetime as dt
import importlib.util
import json
import os
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("calendar_bridge", ROOT / "scripts/calendar_bridge.py")
bridge = importlib.util.module_from_spec(spec)
spec.loader.exec_module(bridge)

class CalendarTests(unittest.TestCase):
    def test_cache_and_url(self):
        day = dt.date(2027, 1, 10)
        url = bridge.calendar_url(day)
        self.assertTrue(url.startswith(bridge.API + "?"))
        self.assertIn("singleEvents=true", url)
        self.assertIn("timeMin=2027-01-10", url)
        self.assertIn("timeMax=2027-01-11", url)
        payload = {"items": [{"summary": "Session\nwith\tcontrol", "start": {"date": "2027-01-10"},
                              "end": {"date": "2027-01-11"}}]}
        cache = bridge.cache_text(payload, day)
        self.assertIn("2027-01-10\t2027-01-11\tSession with control", cache)
        with self.assertRaises(RuntimeError):
            bridge.cache_text(dict(payload, nextPageToken="more"), day)

    def test_refresh_and_failure(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            bridge.atomic_write(root / "credentials.json", "{}")
            response = json.dumps({"items": []}).encode()
            with patch.object(bridge, "private_dir", return_value=root), \
                 patch.object(bridge, "shell_binary", return_value="/fake/openshell"), \
                 patch.object(bridge, "assert_policy"), \
                 patch.object(bridge, "access_token", return_value="fake-token"), \
                 patch.object(bridge, "run_checked", return_value=response) as run:
                bridge.refresh()
                args, stdin = run.call_args.args
                self.assertIn("catai-calendar", args)
                self.assertNotIn("fake-token", " ".join(args))
                self.assertIn(b"fake-token", stdin)
                self.assertEqual((root / "brief.tsv").stat().st_mode & 0o777, 0o600)
                run.side_effect = RuntimeError("offline")
                with self.assertRaises(RuntimeError):
                    bridge.refresh()
                self.assertFalse((root / "brief.tsv").exists())

    def test_policy_fail_closed(self):
        import yaml
        data = yaml.safe_load((ROOT / "security/openshell-calendar-policy.yaml").read_text())
        with patch.object(bridge, "run_checked", return_value=yaml.safe_dump(data).encode()):
            bridge.assert_policy("/fake/openshell")
        data["network_policies"]["calendar_primary_read"]["endpoints"][0]["rules"][0]["allow"]["method"] = "POST"
        with patch.object(bridge, "run_checked", return_value=yaml.safe_dump(data).encode()):
            with self.assertRaises(RuntimeError):
                bridge.assert_policy("/fake/openshell")

    def test_launcher(self):
        # Isolated checkout and synthetic executable, no live inference.
        with tempfile.TemporaryDirectory() as tmp:
            p = Path(tmp)
            (p / "start.sh").write_bytes((ROOT / "start.sh").read_bytes())
            (p / "build").mkdir()
            (p / "model.gguf").touch()
            for name in ("catai", "catai-desktop"):
                exe = p / "build" / name
                exe.write_text('#!/bin/sh\nprintf "app:%s\\n" "$CATAI_CALENDAR_STARTUP"\n')
                exe.chmod(0o700)
            home = p / "home"
            home.mkdir()
            env = dict(os.environ, HOME=str(home), CATAI_GGUF=str(p / "model.gguf"))
            def launch(*args):
                return subprocess.run(["bash", str(p / "start.sh"), *args], env=env,
                                      capture_output=True, text=True, check=True).stdout
            self.assertIn("app:unavailable", launch())
            cal = home / ".catai-calendar"
            cal.mkdir()
            (cal / "credentials.json").touch()
            self.assertIn("app:unavailable", launch("--gui"))
            py = home / ".catai-calendar-venv/bin/python"
            py.parent.mkdir(parents=True)
            py.write_text("#!/bin/sh\nexit 0\n")
            py.chmod(0o700)
            self.assertIn("app:ready", launch("--gui"))
            py.write_text("#!/bin/sh\nexit 1\n")
            self.assertIn("app:unavailable", launch())

if __name__ == "__main__":
    unittest.main()
