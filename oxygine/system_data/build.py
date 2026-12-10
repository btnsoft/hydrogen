#!/usr/bin/env python3
"""Rebuild the engine's built-in data (debug panel, fonts, shaders).

1. original/ -> data/ : copies sources and packs the atlas with oxyresbuild (needs Pillow)
2. data/ -> oxygine/src/oxygine/core/system_data.cpp/.h : embeds the files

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
    subprocess.check_call([sys.executable, os.path.join(tools, "oxyresbuild.py"), "-x", "system/res.json",
                           "--src_data", "data", "--dest_data", os.path.join("data", "system"), "--nopng"])
    shutil.rmtree(os.path.join("data", "system", "anims"))

subprocess.check_call([sys.executable, os.path.join(tools, "embed_files.py"), "data",
                       os.path.join(root, "oxygine", "src", "oxygine", "core", "system_data.cpp"), "system",
                       "--include", "MemoryFileSystem.h"])
