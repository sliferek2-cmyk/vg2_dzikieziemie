#pragma once
namespace DzWorld { struct Codec; }
#include "SurvivalInventoryModel.h"
#include "SurvivalEquipmentModel.h"
#include "SurvivalBuildModel.h"

namespace SurvivalStory
{
    /** Session-only mode; sandbox cannot be reversed without restarting play. */
    enum class Mode { Uninitialized, Story, Sandbox };
    /** Stable persisted IDs: Complete (7) remains the original chapter-I checkpoint. */
    enum class Stage : int { MeetMentor=0, Gather=1, CraftRope=2, CraftCap=3, EquipCap=4, BuildFloor=5,
        Report=6, Complete=7, LearnHammer=8, CraftHammer=9, EquipHammer=10,
        BuildWorkshop=11, ReportWorkshop=12, ChapterTwoComplete=13,
        PrepareStorage=14, DepositWood=15, QueueBoards=16, PrepareHousing=17,
        RecruitResident=18, AssignResident=19, PrepareMarket=20, SellBoards=21,
        BuyFood=22, ExpeditionOre=23, ReportSettlement=24, ChapterThreeComplete=25 };
    /** Knowledge is derived from completed milestones, not from consumable rewards. */
    enum class Skill : int { Gathering, FiberCraft, Tailoring, Construction, AdvancedCraft, Count };
    constexpr int Objectives=static_cast<int>(Stage::Complete);
    constexpr int WoodGoal=6, BarkGoal=6;
    constexpr int HammerRecipe=20;
    constexpr int ChapterTwoEnd=static_cast<int>(Stage::ChapterTwoComplete);
    constexpr int LastStage=static_cast<int>(Stage::ChapterThreeComplete);
    /** Events emitted only after a successful authoritative settlement action. */
    enum class TownEvent { WoodDeposited, BoardsQueued, ResidentAssigned, Sale, Purchase };
    /** Current world requirements, rather than a count of build commands. */
    struct TownFacts { bool Storage=false, Housing=false, HousedResident=false, Market=false; };
    /** Third chapter uses shared settlement and trade, while ownership of actions stays personal. */
    inline bool IsChapterThree(Stage Step) {return Step>=Stage::PrepareStorage && Step<=Stage::ChapterThreeComplete;}
    /** Settlement stages that can be satisfied by observing the shared world. */
    inline bool NeedsTownObservation(Stage Step) {
        return Step==Stage::PrepareStorage || Step==Stage::PrepareHousing || Step==Stage::RecruitResident || Step==Stage::PrepareMarket;
    }
    /** Checkpoint version derives from stable stage range; old payloads stay identical. */
    inline int SaveVersion(Stage Step) {return IsChapterThree(Step)?3:Step>=Stage::LearnHammer && Step<=Stage::ChapterTwoComplete?2:1;}
    /** The highest stage permitted by each known checkpoint version. */
    inline int StageLimit(int Version) {
        return Version==1?Objectives:Version==2?ChapterTwoEnd:Version==3?LastStage:-1;
    }
    /** Chapter one retains its original journal entries and save IDs. */
    inline bool IsChapterTwo(Stage Step) {return Step>=Stage::LearnHammer && Step<=Stage::ChapterTwoComplete;}
    /** First visible objective index for the current chapter. */
    inline int JournalFirst(Stage Step) {return IsChapterThree(Step)?static_cast<int>(Stage::PrepareStorage):IsChapterTwo(Step)?static_cast<int>(Stage::LearnHammer):0;}
    /** Exclusive upper objective index; completion screens are not objectives. */
    inline int JournalEnd(Stage Step) {return IsChapterThree(Step)?LastStage:IsChapterTwo(Step)?ChapterTwoEnd:Objectives;}
    /** Number of completed objectives in the visible chapter. */
    inline int JournalProgress(Stage Step) {
        return std::clamp(static_cast<int>(Step),JournalFirst(Step),JournalEnd(Step))-JournalFirst(Step);
    }
    /** Milestones requiring the player's physical return to the mentor. */
    inline bool NeedsMentor(Stage Step) {
        return Step==Stage::MeetMentor || Step==Stage::Report || Step==Stage::Complete || Step==Stage::ReportWorkshop || Step==Stage::ChapterTwoComplete || Step==Stage::ReportSettlement;
    }

    /** Readable journal name for each valid objective. */
    inline const char* Title(Stage Step)
    {
        switch(Step) {
            case Stage::MeetMentor:return "Nieznajomy w dolinie";
            case Stage::Gather:return "Dary lasu";
            case Stage::CraftRope:return "Pierwsza lina";
            case Stage::CraftCap:return "Własna czapka";
            case Stage::EquipCap:return "W drogę";
            case Stage::BuildFloor:return "Pierwsze schronienie";
            case Stage::Report:return "Powrót do mentora";
            case Stage::Complete:return "Koniec rozdziału I";
            case Stage::LearnHammer:return "Tajemnice kamienia";
            case Stage::CraftHammer:return "Własny młot";
            case Stage::EquipHammer:return "Do pracy";
            case Stage::BuildWorkshop:return "Miejsce dla rzemieślników";
            case Stage::ReportWorkshop:return "Powrót do mentora";
            case Stage::ChapterTwoComplete:return "Koniec rozdziału II";
            case Stage::PrepareStorage:return "Wspólny magazyn";
            case Stage::DepositWood:return "Podziel się drewnem";
            case Stage::QueueBoards:return "Pierwsze zlecenie";
            case Stage::PrepareHousing:return "Dom dla osadnika";
            case Stage::RecruitResident:return "Nowy sąsiad";
            case Stage::AssignResident:return "Każdy ma zadanie";
            case Stage::PrepareMarket:return "Plac targowy";
            case Stage::SellBoards:return "Pierwsze monety";
            case Stage::BuyFood:return "Zapasy";
            case Stage::ExpeditionOre:return "Za polaną";
            case Stage::ReportSettlement:return "Powrót do mentora";
            case Stage::ChapterThreeComplete:return "Koniec rozdziału III";
            default:return "Nieznany cel";
        }
    }

    /** Brief instructions for the tracker; details appear in the mentor dialogue. */
    inline const char* Objective(Stage Step)
    {
        switch(Step) {
            case Stage::MeetMentor:return "Znajdź mentora i naciśnij E.";
            case Stage::Gather:return "Zbierz 6 sztuk drewna i 6 kory.";
            case Stage::CraftRope:return "I   Wytwórz linę z 2 kawałków kory.";
            case Stage::CraftCap:return "Uszyj czapkę z 2 kawałków kory i liny.";
            case Stage::EquipCap:return "Wybierz czapkę i załóż ją klawiszem F.";
            case Stage::BuildFloor:return "B   Postaw podłogę z 3 sztuk drewna.";
            case Stage::Report:return "Wróć do mentora i naciśnij E.";
            case Stage::Complete:return "Rozpocznij rozdział II u mentora.";
            case Stage::LearnHammer:return "I   Na stronie 3 kliknij młot PPM.";
            case Stage::CraftHammer:return "Wytwórz młot z 2 kamieni, gałęzi i liny.";
            case Stage::EquipHammer:return "F   Wyposaż młot jako narzędzie.";
            case Stage::BuildWorkshop:return "B/C   Warsztat (8 drewna, 4 kamienie).";
            case Stage::ReportWorkshop:return "Wróć do mentora i naciśnij E.";
            case Stage::ChapterTwoComplete:return "Rozpocznij rozdział III u mentora.";
            case Stage::PrepareStorage:return "B/C   Magazyn (7 drewna, 2 kamienie).";
            case Stage::DepositWood:return "F2   Złóż w magazynie 1 sztukę drewna.";
            case Stage::QueueBoards:return "F2   Wybierz warsztat. F7 zleca pracę.";
            case Stage::PrepareHousing:return "B/C   Łóżko (3 drewna, 2 kory).";
            case Stage::RecruitResident:return "F2   Werbuj za 4 racje. Poczekaj 30 s.";
            case Stage::AssignResident:return "Zbuduj studnię lub pole i zleć pracę (F2).";
            case Stage::PrepareMarket:return "B/C   Targ (5 drewna, 2 kamienie).";
            case Stage::SellBoards:return "F2   Sprzedaj deski za 3 monety.";
            case Stage::BuyFood:return "F2   Kup jedzenie za 3 monety.";
            case Stage::ExpeditionOre:return "Zdobądź 2 rudy żelaza lub miedzi.";
            case Stage::ReportSettlement:return "Wróć do mentora i naciśnij E.";
            case Stage::ChapterThreeComplete:return "Osada gotowa. Wyrusz w świat.";
            default:return "";
        }
    }

    /** Original tutorial dialogue, bounded to one concise line per stage. */
    inline const char* Dialogue(Stage Step)
    {
        switch(Step) {
            case Stage::MeetMentor:return "Welcome, traveler. Learn the forest before venturing farther.";
            case Stage::Gather:return "Use your axe (5). Fell trees, cut the trunks, then collect with E.";
            case Stage::CraftRope:return "Bark can be twisted into rope. Make one in your backpack.";
            case Stage::CraftCap:return "Now use bark and rope to make something of your own.";
            case Stage::EquipCap:return "Put on your cap. The road begins with small preparations.";
            case Stage::BuildFloor:return "Build a foundation. Every home begins with a first step.";
            case Stage::Report:return "You have learned the basics. Return and tell me what you built.";
            case Stage::Complete:return "Well done. Speak again when you are ready for a workshop lesson.";
            case Stage::LearnHammer:return "Study the stone hammer recipe. Knowledge comes before work.";
            case Stage::CraftHammer:return "Shape stone, bind it to a branch and make your hammer.";
            case Stage::EquipHammer:return "Put the hammer in your utility slot.";
            case Stage::BuildWorkshop:return "Make a workshop. Find eight logs and four stones.";
            case Stage::ReportWorkshop:return "Tell me about your new workshop.";
            case Stage::ChapterTwoComplete:return "Speak again to learn how a settlement works.";
            case Stage::PrepareStorage:return "A storehouse keeps everyone's resources safe.";
            case Stage::DepositWood:return "Open the settlement panel and share a log.";
            case Stage::QueueBoards:return "Order boards from the workshop; production takes time.";
            case Stage::PrepareHousing:return "Build a bed so a new neighbour has a home.";
            case Stage::RecruitResident:return "Deposit food and recruit; a housed worker arrives after training.";
            case Stage::AssignResident:return "Build a well or field and assign the matching role (1 well, 2 field).";
            case Stage::PrepareMarket:return "Set up a market so the village can trade.";
            case Stage::SellBoards:return "Sell finished boards to earn at least three coins.";
            case Stage::BuyFood:return "Spend three coins on food; the trade must succeed.";
            case Stage::ExpeditionOre:return "Explore the valley and bring back two pieces of the same ore.";
            case Stage::ReportSettlement:return "Tell me what you learned. The old ruins may hold our next clue.";
            case Stage::ChapterThreeComplete:return "The settlement is growing. The ruins await a future journey.";
            default:return "";
        }
    }

    /** Names requirements in the journal and disabled recipe rows. */
    inline const char* SkillName(Skill Type)
    {
        switch(Type) {
            case Skill::Gathering:return "Zbieractwo";
            case Skill::FiberCraft:return "Plecionkarstwo";
            case Skill::Tailoring:return "Krawiectwo";
            case Skill::Construction:return "Budownictwo";
            case Skill::AdvancedCraft:return "Zaawansowane rzemiosło";
            default:return "Niedostępne";
        }
    }

    /** One centralized knowledge requirement per existing crafting recipe. */
    inline Skill RequiredForRecipe(int Index)
    {
        if(Index<0 || Index>=SurvivalEquipment::Recipes) return Skill::Count;
        if(Index>=SurvivalEquipment::HarnessRecipe && Index<SurvivalEquipment::HarnessRecipe+6)return Skill::Tailoring;
        if(Index==0 || Index==1) return Skill::FiberCraft;
        if((Index>=3 && Index<=8) || (Index>=23 && Index<=25)) return Skill::Tailoring;
        return Skill::AdvancedCraft;
    }

    /** Chapter progress changes only through successful gameplay operations. */
    class Model
    {
        friend struct DzWorld::Codec;
        Mode CurrentMode=Mode::Uninitialized;
        Stage Step=Stage::MeetMentor;
        std::array<bool,SurvivalEquipment::Recipes> Learned{};
    public:
        /** Starts the chapter once, never re-enables progression after selecting sandbox. */
        bool Begin() {
            if(CurrentMode!=Mode::Uninitialized) return false;
            CurrentMode=Mode::Story; return true;
        }
        /** Enables free testing for the remainder of this play session. */
        bool EnterSandbox() {
            if(CurrentMode==Mode::Sandbox) return false;
            CurrentMode=Mode::Sandbox; return true;
        }
        /** Returns the current session mode. */
        Mode GetMode() const {return CurrentMode;}
        /** Returns the chapter's current milestone. */
        Stage GetStage() const {return Step;}
        /** Whether a particular objective has been completed. */
        bool Completed(Stage Target) const {
            return Target>=Stage::MeetMentor && Target<Stage::ChapterThreeComplete && Target!=Stage::Complete && Target!=Stage::ChapterTwoComplete && Step>Target;
        }
        /** Knowledge is stable after discovery; test mode intentionally bypasses restrictions. */
        bool Knows(Skill Type) const {
            if(Type<Skill::Gathering || Type>=Skill::Count) return false;
            if(CurrentMode!=Mode::Story) return true;
            switch(Type) {
                case Skill::Gathering:return Step>=Stage::Gather;
                case Skill::FiberCraft:return Step>=Stage::CraftRope;
                case Skill::Tailoring:return Step>=Stage::CraftCap;
                case Skill::Construction:return Step>=Stage::BuildFloor;
                case Skill::AdvancedCraft:return Step>=Stage::Complete;
                default:return false;
            }
        }
        /** Whether a recipe may be studied at the current knowledge milestone. */
        bool CanLearnRecipe(int Index) const {return Knows(RequiredForRecipe(Index));}
        /** Recipes require individual study; tutorial lessons and sandbox are exceptions. */
        bool AllowsRecipe(int Index) const {
            return CanLearnRecipe(Index) && (CurrentMode!=Mode::Story || Learned[Index]);
        }
        /** Studies a recipe once, without consuming materials or generating items. */
        bool LearnRecipe(int Index) {
            if(CurrentMode!=Mode::Story || !CanLearnRecipe(Index) || Learned[Index]) return false;
            Learned[Index]=true;
            if(Step==Stage::LearnHammer && Index==HammerRecipe) Step=Stage::CraftHammer;
            return true;
        }
        /** Construction is taught after clothing preparation. */
        bool AllowsBuild() const {return Knows(Skill::Construction);}
        /** Current holdings, not repeated drop/pickup events, satisfy the gathering goal. */
        bool ObserveGathering(const SurvivalInventory::Model& Pack) {
            if(CurrentMode!=Mode::Story) return false;
            if(Step==Stage::ExpeditionOre) {
                using SurvivalInventory::Item;
                if(Pack.Count(Item::IronOre)<2 && Pack.Count(Item::CopperOre)<2) return false;
                Step=Stage::ReportSettlement;return true;
            }
            if(Step!=Stage::Gather) return false;
            if(Pack.Count(SurvivalInventory::Item::Wood)<WoodGoal || Pack.Count(SurvivalInventory::Item::Bark)<BarkGoal) return false;
            Step=Stage::CraftRope; Learned[0]=true; return true;
        }
        /** Only explicit mentor checkpoints advance; returning at other stages gives advice. */
        bool Talk(const SurvivalInventory::Model& Pack) {
            if(CurrentMode!=Mode::Story) return false;
            if(Step==Stage::MeetMentor) {Step=Stage::Gather; ObserveGathering(Pack); return true;}
            if(Step==Stage::Report) {Step=Stage::Complete; return true;}
            // Legacy saves may already know this recipe. Never require re-learning it.
            if(Step==Stage::Complete) {Step=Learned[HammerRecipe]?Stage::CraftHammer:Stage::LearnHammer;return true;}
            if(Step==Stage::ReportWorkshop) {Step=Stage::ChapterTwoComplete;return true;}
            if(Step==Stage::ChapterTwoComplete) {Step=Stage::PrepareStorage;return true;}
            if(Step==Stage::ReportSettlement) {Step=Stage::ChapterThreeComplete;return true;}
            return false;
        }
        /** Observe existing paid structures and active housed residents; no rewards are minted. */
        bool ObserveTown(const TownFacts& F) {
            if(CurrentMode!=Mode::Story || !F.Storage) return false;
            if(Step==Stage::PrepareStorage) {Step=Stage::DepositWood;return true;}
            if(Step==Stage::PrepareHousing && F.Housing) {Step=Stage::RecruitResident;return true;}
            if(Step==Stage::RecruitResident && F.Housing && F.HousedResident) {Step=Stage::AssignResident;return true;}
            if(Step==Stage::PrepareMarket && F.Market) {Step=Stage::SellBoards;return true;}
            return false;
        }
        /** Consume only confirmed transaction events issued by the server, not client requests. */
        bool TownAction(TownEvent Event,int Coins) {
            if(CurrentMode!=Mode::Story) return false;
            if(Step==Stage::DepositWood && Event==TownEvent::WoodDeposited) {Step=Stage::QueueBoards;return true;}
            if(Step==Stage::QueueBoards && Event==TownEvent::BoardsQueued) {Step=Stage::PrepareHousing;return true;}
            if(Step==Stage::AssignResident && Event==TownEvent::ResidentAssigned) {Step=Stage::PrepareMarket;return true;}
            if(Step==Stage::SellBoards && Event==TownEvent::Sale && Coins>=3) {Step=Stage::BuyFood;return true;}
            if(Step==Stage::BuyFood && Event==TownEvent::Purchase) {Step=Stage::ExpeditionOre;return true;}
            return false;
        }
        /** Receives only successful crafting transactions from the inventory. */
        bool Crafted(int Recipe) {
            if(CurrentMode!=Mode::Story) return false;
            if(Step==Stage::CraftRope && Recipe==0) {Step=Stage::CraftCap;Learned[3]=true;return true;}
            if(Step==Stage::CraftCap && Recipe==3) {Step=Stage::EquipCap;return true;}
            if(Step==Stage::CraftHammer && Recipe==HammerRecipe && Learned[HammerRecipe]) {Step=Stage::EquipHammer;return true;}
            return false;
        }
        /** Receives only successful equipment transactions. */
        bool Equipped(SurvivalInventory::Item Type) {
            if(CurrentMode!=Mode::Story) return false;
            if(Step==Stage::EquipCap && Type==SurvivalInventory::Item::Cap) {Step=Stage::BuildFloor;return true;}
            if(Step==Stage::EquipHammer && Type==SurvivalInventory::Item::StoneHammer) {Step=Stage::BuildWorkshop;return true;}
            return false;
        }
        /** Receives only successful paid construction placement transactions. */
        bool Built(SurvivalBuild::Piece Type) {
            if(CurrentMode!=Mode::Story) return false;
            if(Step==Stage::BuildFloor && SurvivalBuild::Slab(Type)) {Step=Stage::Report;return true;}
            if(Step==Stage::BuildWorkshop && Type==SurvivalBuild::Piece::Workshop) {Step=Stage::ReportWorkshop;return true;}
            return false;
        }
    };
}
