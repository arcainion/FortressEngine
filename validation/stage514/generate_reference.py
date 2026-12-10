"""Generate a test-only dual implementation from exact pinned v5.3 source."""
from pathlib import Path
import subprocess
root = Path(__file__).resolve().parents[2]
source = (root / "src/engine.cpp").read_text(encoding="utf-8")
old = subprocess.check_output(
    ["git", "show", "ecfe89402b40bb9ff6d029a21611eeecbedaee70:src/engine.cpp"],
    cwd=root,
).decode("utf-8")
declaration = " int inspect_world_loads(fortress::load::WorldSnapshot& out) const noexcept;"
assert source.count(declaration) == 1
source = source.replace(declaration, declaration + "\n int inspect_world_loads_reference(fortress::load::WorldSnapshot& out) const noexcept;")
start = old.index("int DFWorld::inspect_world_loads(")
end = old.index("\n}\n", start) + 3
reference = old[start:end].replace("DFWorld::inspect_world_loads(", "DFWorld::inspect_world_loads_reference(", 1)
assert "out=std::move(r);return 0;" in reference
(root / "validation/stage514/generated_engine.cpp").write_text(source + "\n" + reference + "\n", encoding="utf-8")
