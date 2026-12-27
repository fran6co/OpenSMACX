"""Whole-project match coverage with unrelated paths and a real compiler client."""

import json




def database(root, names):
    (root / "build/commands.json").write_text(json.dumps([
        {"directory": str(root), "file": name, "arguments": ["compiler", name]} for name in names]))


    # Mapping consistency rejects conflicting owners separately; this check
    # must ask every historical attempt instead of counting one address twice.
