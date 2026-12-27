#include "Modules/ModuleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

class FMiraGameModule final : public FDefaultGameModuleImpl
{
public:
    virtual void StartupModule() override
    {
        FDefaultGameModuleImpl::StartupModule();
#if !WITH_EDITOR
        // Explorer and archive managers start the bootstrap EXE without a map.
        // Set the same valley mode before scenery, saves and art read their flags.
        const TCHAR* Args=FCommandLine::Get();
        if (FParse::Param(Args,TEXT("Dolina1000")) || FParse::Param(Args,TEXT("Dom50")) ||
            FParse::Param(Args,TEXT("SmallValley")) || FCString::Stristr(Args,TEXT("R11SecretTest")) ||
            (FParse::Param(Args,TEXT("DZCheck")) && !FParse::Param(Args,TEXT("MiraQA"))))
            return;
        FCommandLine::Append(TEXT(" -Dolina1000 -DZOrcs"));
        UE_LOG(LogTemp,Display,TEXT("Mira: default valley enabled"));
#endif
    }
};
IMPLEMENT_PRIMARY_GAME_MODULE(FMiraGameModule, SurvivalStarter, "SurvivalStarter");
