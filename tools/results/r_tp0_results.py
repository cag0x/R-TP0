"""Results from a running R-TP0 over IPC: listen to them, or sit between the pipeline and the outputs as a proxy.

The protocol is in docs/pages/ipc.md ("Results"). Standard library only; run it on Windows, next to the app.

    import r_tp0_results as rtp0
    for result in rtp0.listen():
        print(result["text"])
"""

import json
import os
import socket

PORT = 47800


def connect(command):
    """Opens a connection with the running app's token and sends command; returns its file: closing that closes it.

    Raises ConnectionError if the app refuses the command (another proxy is connected, a bad timeout).
    """
    token_path = os.path.join(os.environ["LOCALAPPDATA"], "R-TP0", "ipc-token")
    with open(token_path, encoding="ascii") as f:
        token = f.read().strip()
    conn = socket.create_connection(("127.0.0.1", PORT))
    stream = conn.makefile("rw", encoding="utf-8", newline="\n")
    conn.close()  # the file keeps the connection open, until it is closed itself
    stream.write(f"token {token}\n{command}\n")
    stream.flush()
    reply = stream.readline().strip()
    if reply != "ok":
        stream.close()
        raise ConnectionError(reply or "the app closed the connection")
    return stream


def listen():
    """Yields every result the outputs get, as a dict, until the app closes."""
    with connect("results listen") as stream:
        for line in stream:
            yield json.loads(line)


def proxy(handler, timeout_ms=1000):
    """Hands every result to handler before the outputs get it, until the app closes.

    handler(result) returns the result to pass on (the same dict, or a changed one), or None to drop it. A result
    it takes longer than timeout_ms on goes on unchanged.
    """
    with connect(f"results proxy {timeout_ms}") as stream:  # closed however it ends: an open one holds up every result
        for line in stream:
            result = json.loads(line)
            out = handler(dict(result))
            reply = {"id": result["id"], "drop": True} if out is None else {**out, "id": result["id"]}
            stream.write(json.dumps(reply) + "\n")
            stream.flush()
