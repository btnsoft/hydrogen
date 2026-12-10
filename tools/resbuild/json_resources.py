# -*- coding: utf-8 -*-
"""Reads JSON resource lists into the node tree oxyresbuild walks.

Same rules as the engine's reader (oxygine/src/oxygine/res/JsonResources.cpp): a "resources" array
of entries with a "type", paths relative to the list file, "folder" prepended to "file" and to the
files of "images".
"""

from __future__ import unicode_literals, print_function

import json
import posixpath
from xml.dom import minidom


def _join(a, b):
    if not a:
        return b
    if not b:
        return a
    return a + "/" + b


def _resolve(folder, file):
    return posixpath.normpath(_join(folder, file).replace("\\", "/")).lstrip("/")


def _text(value):
    if value is True:
        return "true"
    if value is False:
        return "false"
    if isinstance(value, (dict, list)):
        raise ValueError("attribute values must be strings, numbers or booleans")
    return str(value)


def _attributes(obj, node, base):
    for key, value in obj.items():
        if key in ("type", "folder", "images") or value is None:
            continue
        text = _text(value)
        if key == "file":
            text = _resolve(base, text)
        node.setAttribute(key, text)


def read(file_path, local_path):
    """Returns the document built from the JSON list at file_path. local_path is its path
    inside the data folder; resource paths become relative to the data folder."""
    with open(file_path, "r", encoding="utf-8") as f:
        data = json.load(f)

    folder = posixpath.dirname(local_path.replace("\\", "/"))
    doc = minidom.Document()
    root = doc.createElement("resources")
    doc.appendChild(root)

    for entry in data["resources"]:
        base = _join(folder, entry.get("folder", ""))
        node = doc.createElement(entry["type"])
        root.appendChild(node)
        _attributes(entry, node, base)
        for image in entry.get("images", []):
            child = doc.createElement("image")
            node.appendChild(child)
            if isinstance(image, dict):
                _attributes(image, child, base)
            else:
                child.setAttribute("file", _resolve(base, image))
    return doc
