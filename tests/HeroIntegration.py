"""Compile the real solo input, training, vitals and HUD methods against a tiny engine adapter."""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "unreal/SurvivalStarter/Source/SurvivalStarter"


def section(file, begin, end=None):
    """Extract engine glue verbatim and fail loudly if a method was renamed."""
    code = (SRC / ("Survival" + file + ".cpp")).read_text(encoding="utf-8-sig")
    start = code.index(begin)
    return code[start:code.index(end, start) if end else None]


def main():
    """Build unit tests and the local adapter integration scenario in a disposable directory."""
    with tempfile.TemporaryDirectory() as temp:
        path = Path(temp)
        cpp = path / "Adapter.cpp"
        cpp.write_text("\n".join([
            (ROOT / "tests/EngineAdapter.inc").read_text(encoding="utf-8"),
            section("InventoryComponent", "void USurvivalInventoryComponent::PracticeHero"),
            section("Character", "bool ASurvivalCharacter::SheetVisible"),
            section("VitalsComponent", "float USurvivalVitalsComponent::Bounded", "/** Applies finite"),
            section("HUD", "namespace DzHeroPanel"),
        ]), encoding="utf-8")
        controls = path / "MapInput.cpp"
        controls.write_text((ROOT / "tests/MapInput.inc").read_text(encoding="utf-8") +
                            section("Character", "void ASurvivalCharacter::NavigateMap", "/** Local showcase controls"),
                            encoding="utf-8")
        for source in [ROOT / "tests/HeroTests.cpp", ROOT / "tests/LanProfiles.cpp", ROOT / "tests/TreeTests.cpp",
                       ROOT / "tests/FieldUI.cpp", controls, cpp]:
            output = path / source.stem
            subprocess.run(["g++", "-std=c++20", "-Wall", "-Wextra", "-Werror",
                            "-fsanitize=undefined", "-fno-sanitize-recover=all",
                            "-I", str(SRC), str(source), "-o", str(output)], check=True)
            subprocess.run([str(output)], check=True)


if __name__ == "__main__":
    main()
