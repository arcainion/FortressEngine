"""Compare native ABI replay bytes across two compiled engine versions.
Generate fixtures with FE_READY_FIXTURES=<existing directory> and run
structural_ready_workshop_tests and structural_scalable_workshop_tests first. Then execute this script with that
fixture directory and paths to the baseline and candidate native libraries.
"""
import ctypes as C
import hashlib
from pathlib import Path
import struct
import sys
import time
import statistics

class Command(C.Structure):
    _fields_ = [("tick", C.c_uint32), ("kind", C.c_int32),
                ("a", C.c_int32), ("b", C.c_int32), ("c", C.c_int32)]


def engine(path):
    lib = C.CDLL(str(Path(path).resolve()))
    lib.df_feature_version.restype = C.c_uint32
    lib.df_abi_version.restype = C.c_uint32
    lib.df_replay.argtypes = [C.c_void_p, C.c_uint32, C.POINTER(Command), C.c_int32, C.c_uint32]
    lib.df_replay.restype = C.c_void_p
    lib.df_destroy.argtypes = [C.c_void_p]
    lib.df_destroy.restype = None
    lib.df_save_size.argtypes = [C.c_void_p, C.POINTER(C.c_uint32)]
    lib.df_save_size.restype = C.c_int32
    lib.df_save.argtypes = [C.c_void_p, C.c_void_p, C.c_uint32]
    lib.df_save.restype = C.c_int32
    lib.df_audit_logistics.argtypes = [C.c_void_p]
    lib.df_audit_logistics.restype = C.c_int32
    assert lib.df_abi_version() == 1
    return lib


def replay(lib, initial, commands, tick):
    source = C.create_string_buffer(initial)
    world = lib.df_replay(source, len(initial), commands, len(commands), tick)
    assert world, "native replay rejected fixture"
    try:
        assert lib.df_audit_logistics(world) == 0
        size = C.c_uint32()
        assert lib.df_save_size(world, C.byref(size)) == 0
        data = C.create_string_buffer(size.value)
        assert lib.df_save(world, data, size.value) == 0
        return data.raw
    finally:
        lib.df_destroy(world)


def main():
    directory = Path(sys.argv[1])
    libs = [engine(p) for p in sys.argv[2:]]
    assert len(libs) == 2 and C.sizeof(Command) == 20
    print("ABI=1 native features:", *(lib.df_feature_version() for lib in libs))
    for name in ("destinations", "release", "batch64", "batch128", "batch256", "held256"):
        initial = (directory / (name + ".initial")).read_bytes()
        expected = (directory / (name + ".expected")).read_bytes()
        journal = (directory / (name + ".journal")).read_bytes()
        tick, count = struct.unpack_from("<II", journal)
        assert len(journal) == 8 + count * 20
        commands = (Command * count)(*(Command(*row) for row in struct.iter_unpack("<Iiiii", journal[8:])))
        timings = [[], []]
        for trial in range(3):
            for i in ((0, 1) if trial % 2 == 0 else (1, 0)):
                start = time.perf_counter()
                result = replay(libs[i], initial, commands, tick)
                timings[i].append(time.perf_counter() - start)
                assert result == expected, f"{name}: canonical bytes differ in library {i}"
        print(f"{name}: replay seconds baseline={timings[0]} candidate={timings[1]} medians={statistics.median(timings[0]):.6f}/{statistics.median(timings[1]):.6f}")
        print(f"{name}: {count} commands, {tick} ticks, {len(expected)} bytes, SHA256={hashlib.sha256(expected).hexdigest()} identical PASS")


if __name__ == "__main__":
    main()
