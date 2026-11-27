#!/usr/bin/env python3
"""Create a harmless deterministic example proposal from the approved CatAI header."""
import json, hashlib
from openshell_import import ROOT, snapshot
name='include/catai/Comfort.hpp'
old=snapshot(ROOT,name)
new=old.decode().replace('#pragma once','#pragma once\n// Thermal comfort presets.',1)
if new==old.decode(): raise SystemExit('Expected pragma not found')
print(json.dumps(dict(target=name,original_sha256=hashlib.sha256(old).hexdigest(),original=old.decode(),replacement=new,explanation='Add a descriptive comment; no behaviour change.'),indent=2))
