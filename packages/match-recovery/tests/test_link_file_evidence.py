"""Synthetic compiler-boundary observations with real file-change controls."""

import hashlib




def stamp(raw):
    return {"sha256": hashlib.sha256(raw).hexdigest(), "size": len(raw)}
