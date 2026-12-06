"""config.py: where the tools find what is not in this repository. Each place is an environment variable.

  D3_LIFT       the game's lift, as dod3-recomp's build makes it (ppu_recomp.h and ppu_recomp_000..013.cpp). Read only.
  D3_LIFT_OUT   where gen.py writes the lift with the hooked functions renamed (a folder of its own; the game's build
                is pointed at it with -DRECOMP_DIR=)
  D3_GAME       a dod3-recomp checkout (its src/, ps3recomp/ and elf/): try.py, reach.py, show.py, inventory.py
  D3_ELF        the decrypted executable (default: $D3_GAME/elf/EBOOT_101.ELF)
  D3_ANALYSIS   ps3recomp's ppu_loader.py output for it, EBOOT_101.functions.json and EBOOT_101.imports.json
                (default: $D3_GAME/out/v101)
  D3_DB         the inventory inventory.py makes, and the lift's index (default: db/ in this repository, not in git)
  D3_REC        recorded calls, one <address>.rec a function (default: work/rec in this repository, not in git)
  D3_TRY        the replay builds, one folder a function (default: work/try in this repository, not in git)
  D3_CLANG      clang-cl (default: C:\\Program Files\\LLVM\\bin\\clang-cl.exe)
  D3_VCVARS     Visual Studio's vcvars64.bat (default: the 2022 Build Tools' usual place)
"""
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def need(name, why=""):
    """The value of a setting that has no default; stops with a message when it is not set."""
    v = os.environ.get(name)
    if not v:
        sys.exit("set %s%s (see tools/config.py)" % (name, ": " + why if why else ""))
    return v


def game():
    return need("D3_GAME", "a dod3-recomp checkout")


def lift():
    return need("D3_LIFT", "the game's lift (the folder with ppu_recomp.h)")


def elf():
    return os.environ.get("D3_ELF") or os.path.join(game(), "elf", "EBOOT_101.ELF")


def analysis():
    return os.environ.get("D3_ANALYSIS") or os.path.join(game(), "out", "v101")


DB = os.environ.get("D3_DB") or os.path.join(ROOT, "db")
REC = os.environ.get("D3_REC") or os.path.join(ROOT, "work", "rec")
TRY = os.environ.get("D3_TRY") or os.path.join(ROOT, "work", "try")
CLANG = os.environ.get("D3_CLANG") or r"C:\Program Files\LLVM\bin\clang-cl.exe"
VCVARS = os.environ.get("D3_VCVARS") or \
    r"C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
