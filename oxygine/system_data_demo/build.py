#!/usr/bin/env python3
"""Rebuild the Demo example's built-in data (fonts, loading animation).

1. original/ -> data/ : copies sources and packs the atlas with oxyresbuild (needs Pillow)
2. data/ -> examples/Demo/src/demo_data.cpp/.h : embeds the files

Run with --embed-only to skip step 1 and only regenerate the C++ files from data/.
"""
import os
import shutil
import subprocess
import sys

here = os.path.dirname(os.path.abspath(__file__))
root = os.path.join(here, "..", "..")
tools = os.path.join(root, "tools")
os.chdir(here)

if "--embed-only" not in sys.argv:
    shutil.rmtree("data", True)
    shutil.copytree("original", "data")
    subprocess.check_call([sys.executable, os.path.join(tools, "oxyresbuild.py"), "-x", "sys_demo/res.json",
                           "--src_data", "data", "--dest_data", os.path.join("data", "sys_demo"), "--nopng"])
    shutil.rmtree(os.path.join("data", "sys_demo", "anims"))

subprocess.check_call([sys.executable, os.path.join(tools, "embed_files.py"), "data",
                       os.path.join(root, "examples", "Demo", "src", "demo_data.cpp"), "demo"])
