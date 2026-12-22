#!/usr/bin/env python3
"""Build autoplay-patcher.html: a one-file page that patches your SWF in the browser."""
import base64, os
import build_autoplay as b
here = os.path.dirname(os.path.abspath(__file__))
code = base64.b64encode(b.compile_bot(open(os.path.join(here, "autopilot.py")).read())).decode()
html = open(os.path.join(here, "patcher_template.html")).read().replace("@@CODE@@", code).replace("@@SHA@@", b.EXPECTED)
open(os.path.join(here, "autoplay-patcher.html"), "w").write(html)
print("wrote autoplay-patcher.html")
