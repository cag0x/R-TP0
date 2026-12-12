"""Example proxy: final results reach the outputs in upper case, and results that are only "uh" or "um" never do.

Run it on Windows while R-TP0 runs: py uppercase_proxy.py
"""

import r_tp0_results as rtp0


def handle(result):
    """Changes or drops one result; see r_tp0_results.proxy()."""
    if result["text"].strip(" .,").lower() in ("uh", "um"):
        return None
    if "final" in result["flags"]:
        result["text"] = result["text"].upper()
    return result


if __name__ == "__main__":
    rtp0.proxy(handle)
