"""Exercise production startup methods with portable controller and pause doubles."""
from pathlib import Path
import subprocess
import shutil
import tempfile
import re
import unittest

SOURCE = (Path(__file__).resolve().parents[2] / "Source/SurvivalStarter/SurvivalCharacter.cpp").read_text(encoding="utf-8")


class StartupTest(unittest.TestCase):
    """Cover late possession, duplicate input, save and pause ownership."""

    def test_entry(self):
        """Drive the original C++ methods from initial possession through confirmation."""
        methods = "\n".join(re.search(r"void ASurvivalCharacter::"+name+r"\(\)\n\{.*?\n\}", SOURCE, re.S).group(0).replace("ASurvivalCharacter::","") for name in ("StartCreator","EnterWorld"))
        stub = """
#include <cassert>
#include <string_view>
constexpr int NM_Standalone=0;
#define TEXT(x) x
struct FCommandLine { static const char* Get(){return "";} };
struct FParse {
    static inline std::string_view flag;
    /** Simulate a single launch option for each session. */
    static bool Param(const char*,const char* key){return flag==key;}
};
using APlayerController=int;
/** Model a nullable controller. */
template<class T> bool Cast(bool value){return value;}
struct UGameplayStatics {
    static inline bool paused=false;
    /** Report the current pause state. */
    static bool IsGamePaused(void*){return paused;}
    /** Simulate a successful pause request. */
    static bool SetGamePaused(void*,bool on){paused=on;return true;}
};
struct Session {
    struct ValleyRef {
        bool valid=false;
        /** The arena needs an active valley. */
        bool IsValid() const{return valid;}
    } Valley;
    int arenas=0,closes=0;
    /** Arena setup must follow the creator and only happen once. */
    void PrepareArena(){assert(closes==1 && !bStylePaused);++arenas;}
    bool MenuVisible=false,bBuildMode=false,pointer=false;
    int MenuSelection=2,FocusRecipe=7,menu=-1,recipe=-1,clicks=0;
    void MenuAction(int i){menu=i;}
    bool BuildPointer(){return pointer;}
    void ChoosePlan(int i){recipe=i;}
    void BuildClick(){++clicks;}
    bool Controller=false,bStartingStyle=false,bStyleStarted=false,bStylePaused=false,bPortrait=false;
    int StyleRow=-1,mode=0,saves=0,opens=0;
    /** Select standalone or network mode. */
    int GetNetMode(){return mode;}
    /** Simulate opening the existing editor. */
    void ToggleStyle(){StyleRow=0;++opens;}
    /** Count writes only. */
    void StyleConfig(bool save){saves+=save;}
    /** Confirm closure happens after the editor releases input. */
    void ToggleInventory(){assert(!bStartingStyle && StyleRow==-1);++closes;}
""" + methods + """
};
/** Simulate one session and repeated input. */
int main(){
    Session ui;
    ui.MenuVisible=ui.bBuildMode=true;
    ui.EnterWorld();assert(ui.menu==2 && !ui.clicks && ui.recipe==-1);
    ui.MenuVisible=false;ui.EnterWorld();assert(ui.clicks==1);
    ui.pointer=true;ui.EnterWorld();assert(ui.recipe==7 && ui.clicks==1 && !ui.saves);
    Session s;
    s.StartCreator();s.EnterWorld();assert(!s.opens && !s.saves);
    s.Controller=true;s.mode=1;s.StartCreator();assert(!s.opens);
    s.mode=0;s.StartCreator();s.StartCreator();
    assert(s.opens==1 && s.bStartingStyle && UGameplayStatics::paused);
    s.bPortrait=true;s.EnterWorld();s.EnterWorld();s.StartCreator();
    assert(s.saves==1 && !s.bPortrait && !UGameplayStatics::paused && s.opens==1 && s.closes==1);
    for(auto flag:{"DuelArena","DZValleyBattle","DZCheck",""}){
        FParse::flag=flag;
        const bool automated=FParse::flag=="DZValleyBattle" || FParse::flag=="DZCheck";
        for(bool valley:{false,true}){
            Session run;
            run.Controller=true;run.Valley.valid=valley;
            run.StartCreator();
            assert(UGameplayStatics::paused==!automated);
            run.EnterWorld();run.EnterWorld();
            assert(!UGameplayStatics::paused && run.saves==int(!automated) && run.closes==1);
            assert(run.arenas==int(valley && FParse::flag=="DuelArena"));
        }
    }
    UGameplayStatics::paused=true;
    Session other;other.Controller=true;other.StartCreator();other.EnterWorld();
    assert(UGameplayStatics::paused);
}
"""
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder) / "startup.cpp"
            source.write_text(stub, encoding="utf-8")
            exe = Path(folder) / "startup.exe"
            if shutil.which("cl.exe"):
                command = ["cl.exe", "/nologo", "/std:c++17", "/EHsc", "/utf-8", source.name]
            else:
                command = ["g++", "-std=c++17", source.name, "-o", exe.name]
            subprocess.run(command, cwd=folder, check=True)
            subprocess.run([str(exe)], check=True)


if __name__ == "__main__":
    unittest.main()
