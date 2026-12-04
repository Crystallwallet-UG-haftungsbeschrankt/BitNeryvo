# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Offline checks for public version notices and explicit consent."""

from __future__ import annotations

import json
from pathlib import Path
import tempfile
import tkinter as tk
import unittest
from unittest import mock

from app import update_notices as notices


def feed(latest="0.1.0-rc5", minimum_safe="0.1.0-rc5"):
    return {"schema": 1, "components": {
        name: {"latest": latest, "minimum_safe": minimum_safe,
               "release_tag": "v1.2.3-rc4"} for name in notices.COMPONENTS}}


class UpdateNoticeTests(unittest.TestCase):
    def test_current_and_future_security_release(self):
        data = notices.parse_feed(json.dumps(feed()).encode())
        self.assertEqual(notices.classify_notice(data["components"]["firmware"]), "current")
        data = notices.parse_feed(json.dumps(feed("0.1.0-rc7", "0.1.0-rc6")).encode())
        for component in notices.COMPONENTS:
            self.assertEqual(notices.classify_notice(data["components"][component]), "security")
        self.assertEqual(notices.classify_notice(data["components"]["psbt"], "0.1.0-rc6"), "newer")

    def test_staged_rc5_feed_keeps_rc4_helpers_compatible(self):
        path = Path(__file__).resolve().parents[3] / "releases/windows-updates.json"
        data = notices.parse_feed(path.read_bytes())
        firmware = data["components"]["firmware"]
        self.assertEqual(notices.classify_notice(firmware, "0.1.0-rc3"), "newer")
        self.assertEqual(notices.classify_notice(firmware, "0.1.0-rc5"), "current")
        self.assertEqual(notices.RELEASE_BASE + firmware["release_tag"],
                         "https://github.com/Crystallwallet-UG-haftungsbeschrankt/BitNeryvo/releases/tag/v1.2.3-rc5")
        for name in ("export", "psbt"):
            self.assertEqual(data["components"][name],
                             {"latest": "0.1.0-rc3", "minimum_safe": "0.0.0", "release_tag": "v1.2.3-rc4"})
            self.assertEqual(notices.classify_notice(data["components"][name], "0.1.0-rc3"), "current")

    def test_strict_schema_rejects_urls_duplicates_oversize_and_bad_versions(self):
        bad = feed()
        bad["components"]["firmware"]["url"] = "https://attacker.example/"
        with self.assertRaises(notices.FeedError):
            notices.parse_feed(json.dumps(bad).encode())
        bad = feed()
        bad["components"]["firmware"]["release_tag"] = "../../other"
        with self.assertRaises(notices.FeedError):
            notices.parse_feed(json.dumps(bad).encode())
        bad = feed("0.1.0-rc5", "0.1.0-rc6")
        with self.assertRaises(notices.FeedError):
            notices.parse_feed(json.dumps(bad).encode())
        with self.assertRaises(notices.FeedError):
            notices.parse_feed(b'{"schema":1,"schema":1,"components":{}}')
        with self.assertRaises(notices.FeedError):
            notices.parse_feed(b" " * (notices.MAX_FEED_BYTES + 1))

    def test_preference_defaults_off_and_can_be_disabled(self):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "pref.json"
            self.assertFalse(notices.load_online_enabled(path))
            notices.save_online_enabled(True, path)
            self.assertTrue(notices.load_online_enabled(path))
            notices.save_online_enabled(False, path)
            self.assertFalse(notices.load_online_enabled(path))

    def test_no_redirect_and_fixed_url(self):
        payload = json.dumps(feed()).encode()

        class FakeResponse:
            status = 200
            def __enter__(self): return self
            def __exit__(self, *args): return None
            def geturl(self): return notices.FEED_URL
            def read(self, limit):
                self_limit.append(limit)
                return payload

        self_limit = []
        opener = mock.Mock()
        opener.open.return_value = FakeResponse()
        with mock.patch.object(notices.urllib.request, "build_opener", return_value=opener):
            self.assertEqual(notices.fetch_feed()["schema"], 1)
        request = opener.open.call_args.args[0]
        self.assertEqual(request.full_url, notices.FEED_URL)
        self.assertEqual(self_limit, [notices.MAX_FEED_BYTES + 1])
        with self.assertRaises(notices.FeedError):
            notices._NoRedirect().redirect_request(request, None, 302, "Found", {},
                                                   "https://attacker.example/")

    def test_panel_offline_then_future_security_alert_without_real_network(self):
        class ImmediateThread:
            def __init__(self, target, daemon): self.target = target
            def start(self): self.target()

        with tempfile.TemporaryDirectory() as temp, mock.patch.object(
                notices, "preference_file", return_value=Path(temp) / "pref.json"), mock.patch.object(
                notices, "fetch_feed", return_value=feed("0.1.0-rc7", "0.1.0-rc6")) as fetch, mock.patch.object(
                notices.threading, "Thread", ImmediateThread):
            root = tk.Tk()
            root.withdraw()
            try:
                panel = notices.install_update_notice(root, "psbt")
                panel.start()
                fetch.assert_not_called()
                self.assertIn("Online-Prüfung aus", panel._status_var.get())
                panel.set_online_enabled(True)
                panel._poll()
                self.assertIn("Sicherheitsupdate erforderlich", panel._status_var.get())
                panel.set_language("en")
                self.assertIn("Security update required", panel._status_var.get())
                self.assertEqual(fetch.call_count, 1)
                panel.set_online_enabled(False)
                self.assertIn("Online checks are off", panel._status_var.get())
            finally:
                root.destroy()


if __name__ == "__main__":
    unittest.main()
