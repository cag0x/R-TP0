"""Tests the Python client for results (tools/results/r_tp0_results.py) against a stand-in for the app: once proxy() or
listen() has ended, its connection is closed, also in a program that goes on. An open one would hold up every result.
"""

import json
import os
import socket
import sys
import tempfile
import threading
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "tools/results"))
import r_tp0_results as rtp0


class Stop(Exception):
    """Ends the proxy from inside its handler."""


def app(server, replies):
    """The app's side: takes one connection, sends a result, and notes the reply and what comes after it."""
    conn, _ = server.accept()
    conn.settimeout(5)
    with conn, conn.makefile("rw", encoding="utf-8", newline="\n") as stream:
        replies += [stream.readline(), stream.readline()]
        stream.write("ok\n" + json.dumps({"id": 1, "text": "hello", "flags": ["final"]}) + "\n")
        stream.flush()
        try:
            replies.append(stream.readline())
        except TimeoutError:
            replies.append("still open")


def run(use):
    """Calls use() with the stand-in listening; returns what the app got after the token and the command."""
    with socket.create_server(("127.0.0.1", 0)) as server:
        rtp0.PORT = server.getsockname()[1]
        replies = []
        thread = threading.Thread(target=app, args=(server, replies))
        thread.start()
        kept = use()  # what use() returns stays alive until the app is done, as in a program that goes on
        thread.join()
        del kept
    assert replies[0] == "token secret\n", replies
    return replies[2]


def stopped_proxy():
    """A proxy whose handler raises; the error is kept, as an interactive Python keeps the last one."""

    def handler(result):
        raise Stop

    try:
        rtp0.proxy(handler)
    except Stop as error:
        return error


def stopped_listener():
    """A listener that is closed after its first result."""
    results = rtp0.listen()
    assert next(results)["text"] == "hello"
    results.close()
    return results


with tempfile.TemporaryDirectory() as folder:
    os.environ["LOCALAPPDATA"] = folder
    Path(folder, "R-TP0").mkdir()
    Path(folder, "R-TP0", "ipc-token").write_text("secret\n", encoding="ascii")
    for use in (stopped_proxy, stopped_listener):
        got = run(use)
        assert got == "", f"{use.__name__}: the app should see the connection close, but got {got!r}"
print("ok")
