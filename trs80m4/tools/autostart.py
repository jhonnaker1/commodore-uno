#!/usr/bin/env python3
"""Starts UNO in BMTRS80's live simulator, for `make run`:

    python3 tools/autostart.py PORT

It waits for the simulator's page to answer, gives LS-DOS time to boot,
then types at it through the page's /key requests what a player would:
a date (LS-DOS 6.3.1's dates end in 2011), ENTER for the time, and UNO,
which LS-DOS finds on the disk in drive :1. The keys are held as long as
LS-DOS wants them. If anything is typed over, type the rest on the page."""
import sys
import time
import urllib.request

BASE = "http://127.0.0.1:%s" % (sys.argv[1] if len(sys.argv) > 1 else "8070")
USAGE = {"\n": 40, "/": 56}
for i, c in enumerate("abcdefghijklmnopqrstuvwxyz"):
    USAGE[c] = 4 + i
for i, c in enumerate("1234567890"):
    USAGE[c] = 30 + i


def get(path):
    return urllib.request.urlopen(BASE + path, timeout=5).read()


def type_text(text):
    for c in text:
        u = USAGE[c.lower()]
        get("/key?u=%d&p=1" % u)
        time.sleep(0.15)
        get("/key?u=%d&p=0" % u)
        time.sleep(0.15)


for _ in range(100):
    try:
        get("/")
        break
    except OSError:
        time.sleep(0.2)
else:
    sys.exit("autostart: no simulator at " + BASE)

time.sleep(9)            # the boot, up to the date prompt
type_text("11/29/87\n")
time.sleep(4)
type_text("\n")          # no time
time.sleep(4)
type_text("uno\n")
