# Claude Talk. Idea and design: mikeoverbay. Copyright (c) 2026 mikeoverbay. MIT license, see LICENSE.
# Shows the words of a voice call beside the green face as they are spoken:  python call_words.py log.jsonl  (python call_words.py log.jsonl try N: prints what it would send from the last N million bytes)
# Reads only the lines "User (voice): ..." and "Claude (voice): ..." of ONE session's own log on this PC. Keeps nothing, writes nothing, sends nothing to the net.
import sys, os, re, json, time, subprocess
if len(sys.argv) < 2 or not os.path.isfile(sys.argv[1]): sys.exit("Which log? python call_words.py session.jsonl\nThe logs of Claude Code are in " + os.path.join(os.path.expanduser("~"), ".claude", "projects") + ", one folder per project, one file per session.")
HERE = os.path.dirname(os.path.abspath(__file__)); FACE = next((p for p in (os.path.join(HERE, "Claude Talk.exe"), os.path.join(HERE, "release", "Claude Talk.exe")) if os.path.isfile(p)), None) or sys.exit("Claude Talk.exe is missing.")
LOG = sys.argv[1]; TRY = sys.argv[2:3] == ["try"]
def spoken(line):  # who and words, or nothing
    if b'"queue-operation"' not in line[:120] or b' (voice): ' not in line: return None
    try: r = json.loads(line)
    except ValueError: return None
    c = r.get("content"); m = re.match(r"(User|Claude) \(voice\): (.+)", c, re.S) if r.get("operation") == "enqueue" and isinstance(c, str) else None
    return ("me" if m[1] == "User" else "claude", " ".join(m[2].split())) if m else None
def face(*a):
    if TRY: print(a, flush=True); return
    try: subprocess.run([FACE, *a], timeout=10, creationflags=0x08000000)
    except (OSError, subprocess.TimeoutExpired) as e: print("the face did not answer:", type(e).__name__, flush=True)
def show(lines):
    joined = []
    for who, text in lines:
        if joined and joined[-1][0] == who: joined[-1][1] += " " + text  # one speaker, one paragraph
        else: joined.append([who, text])
    for who, text in joined:
        face("--show", text, "--who", who); order = re.fullmatch(r"(?:claude,? )?(?:turn )?subtitles,? (on|off)[.!]?", text.lower()) if who == "me" else None
        if order: face("--subtitles", order[1])
        if not TRY: time.sleep(.15)
f = open(LOG, "rb"); f.seek(max(0, os.path.getsize(LOG) - int(sys.argv[3]) * 10 ** 6) if TRY else 0, 0 if TRY else 2); rest, got, quiet = b"", [], 0
print("listening", flush=True)
while True:
    new = f.read(1 << 24)
    if new:
        *whole, rest = (rest + new).split(b"\n"); fresh = [s for s in map(spoken, whole) if s]; got += fresh; quiet = 0 if fresh else quiet + 1
    else: quiet += 1
    if got and (quiet > 1 or TRY): show(got); got = []
    if TRY and not new: break
    time.sleep(0 if TRY else .15)
