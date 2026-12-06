"""guard.py: keeps several test runs at once from filling the PC's memory (Windows).

  slot()          waits for one of SLOTS places and for MIN_GB of free memory; held until this process ends
  run(cmd, ...)   subprocess.run with a memory limit (LIMIT_GB) and a time limit; children end with this process

Environment: D3_SLOTS (8), D3_MIN_GB (3.0), D3_LIMIT_GB (2.0). The places are files in $D3_TRY/slots.
"""
import ctypes
import ctypes.wintypes as W
import msvcrt
import os
import random
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import config  # noqa: E402

SLOTS = int(os.environ.get("D3_SLOTS", "8"))
MIN_GB = float(os.environ.get("D3_MIN_GB", "3.0"))
LIMIT_GB = float(os.environ.get("D3_LIMIT_GB", "2.0"))
_held = None


class _Mem(ctypes.Structure):
    _fields_ = [("n", W.DWORD), ("load", W.DWORD)] + [(x, ctypes.c_ulonglong) for x in (
        "total", "avail", "page", "pageavail", "virt", "virtavail", "ext")]


def free_gb():
    m = _Mem()
    m.n = ctypes.sizeof(m)
    ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(m))
    return m.avail / (1 << 30)


def slot(minutes=60):
    """Holds a place for this process (a byte of slots/slot_N locked: the system frees it when the process ends)."""
    global _held
    if os.environ.get("D3_SLOT_HELD"):
        return
    d = os.path.join(config.TRY, "slots")
    os.makedirs(d, exist_ok=True)
    end, said = time.time() + minutes * 60, 0
    while True:
        if free_gb() >= MIN_GB:
            for i in random.sample(range(SLOTS), SLOTS):
                f = open(os.path.join(d, "slot_%d" % i), "a+")
                try:
                    f.seek(0)
                    msvcrt.locking(f.fileno(), msvcrt.LK_NBLCK, 1)
                except OSError:
                    f.close()
                    continue
                _held = f
                os.environ["D3_SLOT_HELD"] = "1"
                return
        if time.time() > end:
            sys.exit("no free place, or less than %.1f GB of memory free, for %d minutes" % (MIN_GB, minutes))
        if time.time() - said > 120:
            print("waiting for a place (%.1f GB of memory free)" % free_gb(), flush=True)
            said = time.time()
        time.sleep(1 + random.random())


class _Basic(ctypes.Structure):
    _fields_ = [("a", ctypes.c_int64), ("b", ctypes.c_int64), ("flags", W.DWORD), ("mn", ctypes.c_size_t), ("mx", ctypes.c_size_t),
                ("np", W.DWORD), ("aff", ctypes.c_size_t), ("prio", W.DWORD), ("sched", W.DWORD)]


class _Ext(ctypes.Structure):
    _fields_ = [("basic", _Basic), ("io", ctypes.c_ulonglong * 6), ("process", ctypes.c_size_t), ("job", ctypes.c_size_t),
                ("pp", ctypes.c_size_t), ("pj", ctypes.c_size_t)]


def run(cmd, limit_gb=None, seconds=1800, **kw):
    k = ctypes.WinDLL("kernel32", use_last_error=True)
    k.CreateJobObjectW.restype = W.HANDLE
    k.CreateJobObjectW.argtypes = [ctypes.c_void_p, ctypes.c_void_p]
    k.SetInformationJobObject.argtypes = [W.HANDLE, ctypes.c_int, ctypes.c_void_p, W.DWORD]
    k.AssignProcessToJobObject.argtypes = [W.HANDLE, W.HANDLE]
    job = k.CreateJobObjectW(None, None)
    e = _Ext()
    e.basic.flags = 0x100 | 0x2000            # a limit a process; all end when the job's handle closes
    e.process = int((limit_gb or LIMIT_GB) * (1 << 30))
    if not k.SetInformationJobObject(job, 9, ctypes.byref(e), ctypes.sizeof(e)):
        raise OSError("the memory limit was refused (%d)" % ctypes.get_last_error())
    p = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, **kw)
    if not k.AssignProcessToJobObject(job, int(p._handle)):
        p.kill()
        raise OSError("the program was not put under the limit (%d)" % ctypes.get_last_error())
    try:
        out, err = p.communicate(timeout=seconds)
    except subprocess.TimeoutExpired:
        p.kill()
        out, err = p.communicate()
        err += "\nstopped: longer than %d s\n" % seconds
    if p.returncode and p.returncode not in (1, 2):
        err += "\n(ended with 0x%X; the memory limit is %.1f GB)\n" % (p.returncode & 0xFFFFFFFF, e.process / (1 << 30))
    return subprocess.CompletedProcess(cmd, p.returncode, out, err)
