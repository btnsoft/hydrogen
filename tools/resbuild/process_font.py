# -*- coding: utf-8 -*-

from __future__ import unicode_literals
from __future__ import absolute_import
from __future__ import division
from __future__ import print_function

from . import process


class font_Processor(process.Process):
    create_folder = False
    node_id = "font"

    def __init__(self):
        pass

    def process(self, context, walker):
        el = walker.root

        # note: variable unused
        file_name = el.getAttribute("file")

        meta = walker.root_meta
        
        path = context.src_data + walker.getPath("file")
        # BMFont text format: info face=".." size=24 ...
        data = open(path, "r").read()
        pos = data.find("size=") + 5
        end = data.find(" ", pos)
        size = int(data[pos:end])

        size = int(abs(size) * walker.scale_factor)            
        
        meta.setAttribute("size", str(size))
        meta.setAttribute("sf", str(1))
