#!/usr/bin/env python3
"""Reads a crash.dmp written by the app's crash handler: the exception, the modules, and a stack trace of the
crashed thread named with addr2line.

Usage: tools/readdump.py [crash.dmp] [dir with the matching .exe/.dll builds, searched recursively; default build/]

The trace is a stack scan: every value on the crashed thread's stack that points just after a call instruction in
one of our modules (found under the build dir). It can include a few stale frames from earlier calls, and it skips
Windows' own DLLs, whose code isn't on disk here. tools/symbolize.sh names the exact unwound trace from run.log.
"""

import os
import struct
import subprocess
import sys
from pathlib import Path

EXCEPTION_NAMES = {
    0xC0000005: "access violation",
    0xC00000FD: "stack overflow",
    0xC0000094: "integer divide by zero",
    0xC000001D: "illegal instruction",
    0xC0000409: "stack buffer overrun (fail fast)",
    0x80000003: "breakpoint",
    0x20474343: "uncaught C++ exception",
}
THREAD_LIST, MODULE_LIST, MEMORY_LIST, EXCEPTION, MEMORY64_LIST = 3, 4, 5, 6, 9
CONTEXT_RSP, CONTEXT_RIP = 0x98, 0xF8  # offsets in the x64 CONTEXT


def localappdata_dump():
    out = subprocess.run(["cmd.exe", "/c", "echo %LOCALAPPDATA%"], capture_output=True, text=True, cwd="/mnt/c")
    win = out.stdout.strip()
    path = subprocess.run(["wslpath", win], capture_output=True, text=True).stdout.strip()
    return os.path.join(path, "R-TP0", "crash.dmp")


class Dump:
    def __init__(self, path):
        self.data = Path(path).read_bytes()
        if self.data[:4] != b"MDMP":
            sys.exit(f"{path}: not a minidump")
        count, rva = struct.unpack_from("<II", self.data, 8)
        self.timestamp = struct.unpack_from("<I", self.data, 20)[0]
        self.streams = {}
        for i in range(count):
            kind, size, at = struct.unpack_from("<III", self.data, rva + 12 * i)
            self.streams[kind] = (size, at)
        self.memory = self._memory()

    def u32(self, at):
        return struct.unpack_from("<I", self.data, at)[0]

    def u64(self, at):
        return struct.unpack_from("<Q", self.data, at)[0]

    def string(self, rva):
        n = self.u32(rva)
        return self.data[rva + 4 : rva + 4 + n].decode("utf-16-le")

    def modules(self):
        if MODULE_LIST not in self.streams:
            return []
        at = self.streams[MODULE_LIST][1]
        out = []
        for i in range(self.u32(at)):
            m = at + 4 + 108 * i
            base, size = self.u64(m), self.u32(m + 8)
            stamp, name_rva = self.u32(m + 16), self.u32(m + 20)
            out.append((base, size, stamp, self.string(name_rva)))
        return out

    def _memory(self):  # [(start address, file offset, size)]
        ranges = []
        if MEMORY_LIST in self.streams:
            at = self.streams[MEMORY_LIST][1]
            for i in range(self.u32(at)):
                d = at + 4 + 16 * i
                ranges.append((self.u64(d), self.u32(d + 12), self.u32(d + 8)))
        if MEMORY64_LIST in self.streams:
            at = self.streams[MEMORY64_LIST][1]
            n, offset = self.u64(at), self.u64(at + 8)
            for i in range(n):
                start, size = struct.unpack_from("<QQ", self.data, at + 16 + 16 * i)
                ranges.append((start, offset, size))
                offset += size
        return ranges

    def read(self, address, size):
        for start, offset, length in self.memory:
            if start <= address and address + size <= start + length:
                return self.data[offset + address - start : offset + address - start + size]
        return None

    def threads(self):  # [(thread id, stack start, stack bytes, context offset)]
        if THREAD_LIST not in self.streams:
            return []
        at = self.streams[THREAD_LIST][1]
        out = []
        for i in range(self.u32(at)):
            t = at + 4 + 48 * i
            tid = self.u32(t)
            stack_start, stack_size, stack_rva = self.u64(t + 24), self.u32(t + 32), self.u32(t + 36)
            context_rva = self.u32(t + 44)
            out.append((tid, stack_start, self.data[stack_rva : stack_rva + stack_size], context_rva))
        return out

    def exception(self):  # (thread id, code, address, parameters, context offset) or None
        if EXCEPTION not in self.streams:
            return None
        at = self.streams[EXCEPTION][1]
        tid, code, address, n = self.u32(at), self.u32(at + 8), self.u64(at + 24), self.u32(at + 32)
        params = [self.u64(at + 40 + 8 * i) for i in range(min(n, 15))]
        return tid, code, address, params, self.u32(at + 164)


class PeFile:
    """A local .exe/.dll: its image base, timestamp, and code bytes by RVA."""

    def __init__(self, path):
        self.path = path
        d = Path(path).read_bytes()
        pe = struct.unpack_from("<I", d, 0x3C)[0]
        self.timestamp = struct.unpack_from("<I", d, pe + 8)[0]
        n_sections, opt_size = struct.unpack_from("<H", d, pe + 6)[0], struct.unpack_from("<H", d, pe + 20)[0]
        self.image_base = struct.unpack_from("<Q", d, pe + 24 + 24)[0]
        self.sections = []
        for i in range(n_sections):
            s = pe + 24 + opt_size + 40 * i
            vsize, va, raw_size, raw = struct.unpack_from("<IIII", d, s + 8)
            self.sections.append((va, max(vsize, raw_size), raw, raw_size))
        self.d = d

    def bytes_at(self, rva, n):
        for va, size, raw, raw_size in self.sections:
            if va <= rva and rva + n <= va + raw_size:
                return self.d[raw + rva - va : raw + rva - va + n]
        return None

    def follows_call(self, rva):
        """True if rva is right after a call instruction: then it's a return address, not just a code pointer."""
        b = self.bytes_at(rva - 7, 7)
        if not b:
            return False
        if b[2] == 0xE8:  # call rel32
            return True
        # call r/m64: FF /2, optionally after a REX prefix, 2 to 7 bytes long
        for length in range(2, 8):
            i = 7 - length
            op = i + (1 if 0x40 <= b[i] <= 0x4F else 0)
            if op + 1 < 7 and b[op] == 0xFF and (b[op + 1] >> 3) & 7 == 2:
                return True
        return False


def find_local(build_dir, name, stamp):
    """The module's file in the build: the build the dump came from (same PE timestamp) and, of copies of it, the
    largest, which keeps its debug info (a release package's copy is stripped)."""
    found = []
    for root, dirs, files in os.walk(build_dir):
        dirs[:] = [d for d in dirs if d != "CMakeFiles"]
        found += [os.path.join(root, f) for f in files if f.lower() == name.lower()]
    if not found:
        return None
    return max(found, key=lambda p: (PeFile(p).timestamp == stamp, os.path.getsize(p)))


def symbolize(pe, rvas):
    if not rvas:
        return []
    out = subprocess.run(
        ["x86_64-w64-mingw32-addr2line", "-f", "-C", "-i", "-p", "-e", pe.path]
        + [hex(pe.image_base + r) for r in rvas],
        capture_output=True,
        text=True,
    ).stdout
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__))) + "/"
    names = []  # one per address: inlined callers (-i) come as extra " (inlined by) ..." lines, joined here
    for line in out.splitlines():
        if line.startswith(" (inlined by)") and names:
            names[-1] += "\n        " + line.strip()
        else:
            names.append(line)
    return [n.replace(root, "") for n in names]


def main():
    dump_path = sys.argv[1] if len(sys.argv) > 1 else localappdata_dump()
    build_dir = sys.argv[2] if len(sys.argv) > 2 else os.path.join(os.path.dirname(__file__), "..", "build")
    dump = Dump(dump_path)

    modules = []  # (base, size, name, PeFile or None)
    print("modules:")
    for base, size, stamp, path in dump.modules():
        name = path.replace("\\", "/").split("/")[-1]
        local = find_local(build_dir, name, stamp)
        pe = PeFile(local) if local else None
        note = ""
        if pe and pe.timestamp != stamp:
            note = "  WARNING: the local file is a different build, names may be wrong"
        if pe:
            print(f"  {base:#018x} {name}  ({os.path.relpath(local)}){note}")
        modules.append((base, size, name, pe))

    def where(address):
        for base, size, name, pe in modules:
            if base <= address < base + size:
                return name, address - base, pe
        return None, 0, None

    exc = dump.exception()
    if exc:
        tid, code, address, params, context = exc
        what = EXCEPTION_NAMES.get(code, "exception")
        if code == 0xC0000005 and len(params) >= 2:
            what += (
                f" {['reading', 'writing', '?', '?', '?', '?', '?', '?', 'executing'][min(params[0], 8)]}"
                f" {params[1]:#x}"
            )
        name, offset, _ = where(address)
        print(f"\ncrash: {what} (code {code:#010x}) at {name or '?'}+{offset:#x}, thread {tid}")
        threads = [t for t in dump.threads() if t[0] == tid]
    else:
        print("\nno exception record (written from std::terminate): scanning every thread")
        threads = dump.threads()

    for tid, stack_start, stack, context in threads:
        if exc and tid == exc[0]:
            context = exc[4]
        rip, rsp = dump.u64(context + CONTEXT_RIP), dump.u64(context + CONTEXT_RSP)
        frames = [rip]
        for i in range(max(0, rsp - stack_start) & ~7, len(stack) - 7, 8):
            value = struct.unpack_from("<Q", stack, i)[0]
            name, offset, pe = where(value)
            if pe and pe.follows_call(offset):
                frames.append(value)
        print(f"\nthread {tid} (stack scan from rsp {rsp:#x}):")
        by_module = {}
        for f in frames:
            name, offset, pe = where(f)
            if pe:
                by_module.setdefault(pe.path, (pe, []))[1].append(offset)
        names = {path: iter(symbolize(pe, offsets)) for path, (pe, offsets) in by_module.items()}
        for n, f in enumerate(frames):
            name, offset, pe = where(f)
            label = next(names[pe.path]) if pe else "(Windows or not ours)"
            print(f"  #{n} {name or '?'}+{offset:#x}  {label}")


if __name__ == "__main__":
    main()
