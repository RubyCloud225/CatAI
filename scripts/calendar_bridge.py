#!/usr/bin/env python3
"""Operator-only Google Calendar bridge. No model commands or host API fallback."""
import argparse
import datetime as dt
import json
import os
from pathlib import Path
import re
import shutil
import stat
import subprocess
import tempfile
import urllib.parse

SCOPE = "https://www.googleapis.com/auth/calendar.events.owned.readonly"
TOKEN_URL = "https://oauth2.googleapis.com/token"
AUTH_URL = "https://accounts.google.com/o/oauth2/auth"
API = "https://www.googleapis.com/calendar/v3/calendars/primary/events"
SANDBOX = "catai-calendar"
ROOT = Path(__file__).resolve().parent.parent
MAX_RESPONSE = 262144
MAX_EVENTS = 100

def private_dir():
    path = Path.home() / ".catai-calendar"
    path.mkdir(mode=0o700, exist_ok=True)
    st = path.lstat()
    if not stat.S_ISDIR(st.st_mode) or st.st_uid != os.getuid() or st.st_mode & 0o077:
        raise RuntimeError("Calendar directory must be owner-only and not a symlink")
    return path

def read_private(path):
    fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)
    with os.fdopen(fd, "rb") as f:
        st = os.fstat(f.fileno())
        if not stat.S_ISREG(st.st_mode) or st.st_uid != os.getuid() or st.st_mode & 0o077 or st.st_nlink != 1:
            raise RuntimeError("Calendar credentials must be owner-only regular files")
        data = f.read(MAX_RESPONSE + 1)
        if len(data) > MAX_RESPONSE:
            raise RuntimeError("Calendar credentials too large")
        return json.loads(data)

def atomic_write(path, content):
    fd, tmp = tempfile.mkstemp(prefix=".stage-", dir=path.parent)
    try:
        with os.fdopen(fd, "w", encoding="utf-8") as f:
            f.write(content)
            f.flush()
            os.fsync(f.fileno())
        os.replace(tmp, path)
    finally:
        if os.path.exists(tmp):
            os.unlink(tmp)

def shell_binary():
    binary = shutil.which("openshell")
    if not binary:
        raise RuntimeError("OpenShell is unavailable")
    return binary

def run_checked(args, input_data=None, seconds=15):
    # No shell, no credential in argv, no raw remote output in diagnostics.
    result = subprocess.run(args, input=input_data or b"", capture_output=True, timeout=seconds, check=False)
    if result.returncode or len(result.stdout) > MAX_RESPONSE:
        raise RuntimeError("OpenShell request failed or exceeded its output limit")
    return result.stdout

def assert_policy(binary):
    import yaml
    expected = yaml.safe_load((ROOT / "security/openshell-calendar-policy.yaml").read_text())
    actual = yaml.safe_load(run_checked([binary, "sandbox", "get", SANDBOX, "--policy-only"]))
    if not isinstance(actual, dict):
        raise RuntimeError("Unable to inspect effective calendar policy")
    # Deliberately exact: unknown/default-expanded policies require review, never fall back.
    for key in ("version", "filesystem_policy", "landlock", "process", "network_policies"):
        if actual.get(key) != expected[key]:
            raise RuntimeError("Effective calendar policy differs from the reviewed template")
    if set(actual) != set(expected):
        raise RuntimeError("Unexpected effective calendar policy fields")

def setup(client_file):
    from google_auth_oauthlib.flow import InstalledAppFlow
    binary = shell_binary()
    assert_policy(binary)
    root = private_dir()
    with open(client_file, "rb") as f:
        config = json.loads(f.read(MAX_RESPONSE + 1))
    installed = config.get("installed", {})
    if (not installed or installed.get("token_uri") != TOKEN_URL
            or installed.get("auth_uri") not in (AUTH_URL, "https://accounts.google.com/o/oauth2/v2/auth")):
        raise RuntimeError("Use a Google OAuth desktop-client JSON with official endpoints")
    flow = InstalledAppFlow.from_client_config({"installed": installed}, [SCOPE], autogenerate_code_verifier=True)
    credentials = flow.run_local_server(host="127.0.0.1", port=0, open_browser=True,
                                        access_type="offline", prompt="consent", timeout_seconds=180)
    if not credentials.refresh_token or set(credentials.granted_scopes or credentials.scopes or []) != {SCOPE}:
        raise RuntimeError("Expected exactly the read-only owned-event scope and refresh token")
    record = {"client_id": credentials.client_id, "client_secret": credentials.client_secret,
              "refresh_token": credentials.refresh_token, "scopes": [SCOPE]}
    atomic_write(root / "credentials.json", json.dumps(record))
    print("Read-only Google Calendar authorised. Refreshing on the next CatAI launch.")

def access_token(record):
    from google.oauth2.credentials import Credentials
    from google.auth.transport.requests import Request
    import requests
    if record.get("scopes") != [SCOPE] or not all(isinstance(record.get(k), str) and record[k]
                                                   for k in ("client_id", "client_secret", "refresh_token")):
        raise RuntimeError("Calendar consent record has an unexpected scope or format")
    credential = Credentials.from_authorized_user_info(record, [SCOPE])
    with requests.Session() as session:
        session.trust_env = False
        transport = Request(session=session)
        def request(*args, **kwargs):
            kwargs["timeout"] = 8
            return transport(*args, **kwargs)
        credential.refresh(request)
    if set(credential.granted_scopes or credential.scopes or []) != {SCOPE}:
        raise RuntimeError("Refreshed credential scope differs from consent")
    token = credential.token
    if not isinstance(token, str) or not re.fullmatch(r"[A-Za-z0-9._~+/-]+={0,2}", token) or len(token)>4096:
        raise RuntimeError("Unexpected access-token format")
    return token

def day_bounds(day):
    return tuple(dt.datetime.combine(d, dt.time.min).astimezone().isoformat(timespec="seconds")
                 for d in (day, day + dt.timedelta(days=1)))

def calendar_url(day):
    start, end = day_bounds(day)
    return API + "?" + urllib.parse.urlencode({
        "timeMin": start, "timeMax": end, "singleEvents": "true", "orderBy": "startTime",
        "showDeleted": "false", "maxResults": MAX_EVENTS,
        "fields": "nextPageToken,items(summary,start,end,status)"
    })

def event_time(value):
    if "dateTime" in value:
        parsed = dt.datetime.fromisoformat(value["dateTime"].replace("Z", "+00:00"))
        if parsed.tzinfo is None:
            raise ValueError("Calendar timestamp lacks timezone")
        return parsed.astimezone().isoformat(timespec="minutes")
    return dt.date.fromisoformat(value["date"]).isoformat()

def safe_title(value):
    # Preserve UTF-8 while excluding controls and bidi formatting.
    import unicodedata
    title = "".join(" " if unicodedata.category(c).startswith("C") else c for c in str(value or "Busy"))
    return title.encode("utf-8")[:240].decode("utf-8", "ignore").strip() or "Busy"

def cache_text(payload, day):
    if not isinstance(payload, dict) or not isinstance(payload.get("items"), list):
        raise RuntimeError("Invalid calendar response")
    if payload.get("nextPageToken") or len(payload["items"]) > MAX_EVENTS:
        raise RuntimeError("Calendar day exceeds the bounded event limit")
    lines = ["CATAI-CALENDAR-1", day.isoformat()]
    for event in payload["items"]:
        if event.get("status") == "cancelled":
            continue
        start, end = event_time(event["start"]), event_time(event["end"])
        lines.append("\t".join((start, end, safe_title(event.get("summary")))))
    return "\n".join(lines) + "\n"

def refresh():
    root = private_dir()
    cache = root / "brief.tsv"
    cache.unlink(missing_ok=True)  # Never show an old successful snapshot as current after failure.
    record = read_private(root / "credentials.json")
    binary = shell_binary()
    assert_policy(binary)
    token = access_token(record)
    day = dt.date.today()
    # The short-lived token travels only through stdin to the dedicated sandbox; never in argv.
    config = ('header = "Authorization: Bearer ' + token + '"\n').encode("ascii")
    raw = run_checked([binary, "sandbox", "exec", "-n", SANDBOX, "--no-tty", "--timeout", "15",
                       "--", "/usr/bin/curl", "-q", "--config", "-", "--silent", "--fail",
                       "--max-time", "10", "--max-filesize", str(MAX_RESPONSE),
                       "--proto", "=https", "--request", "GET", "--url", calendar_url(day)],
                      config, seconds=20)
    atomic_write(cache, cache_text(json.loads(raw), day))
    print("Today's calendar refreshed.")

def main():
    parser = argparse.ArgumentParser()
    sub = parser.add_subparsers(dest="action", required=True)
    sub.add_parser("refresh")
    sub.add_parser("disable")
    auth = sub.add_parser("setup")
    auth.add_argument("client_json")
    args = parser.parse_args()
    try:
        if args.action == "setup":
            setup(args.client_json)
        elif args.action == "refresh":
            refresh()
        else:
            root = private_dir()
            for filename in ("credentials.json", "brief.tsv"):
                (root / filename).unlink(missing_ok=True)
            print("Local calendar credentials/cache removed. Revoke access in Google Account too.")
    except Exception as exc:
        # Never echo exceptions containing credentials, OAuth URLs or calendar data.
        print("Calendar operation failed (" + type(exc).__name__ + "). Check consent, local gateway, effective policy and curl.")
        return 1
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
