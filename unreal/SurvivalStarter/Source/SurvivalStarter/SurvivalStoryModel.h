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
        BuildWorkshop=11, ReportWorkshop=12, ChapterTwoComplete=13 };
    /** Knowledge is derived from completed milestones, not from consumable rewards. */
    enum class Skill : int { Gathering, FiberCraft, Tailoring, Construction, AdvancedCraft, Count };
    constexpr int Objectives=static_cast<int>(Stage::Complete);
    constexpr int WoodGoal=6, BarkGoal=6;
    constexpr int HammerRecipe=20;
    constexpr int LastStage=static_cast<int>(Stage::ChapterTwoComplete);
    /** Chapter one retains its original journal entries and save IDs. */
    inline bool IsChapterTwo(Stage Step) {return Step>=Stage::LearnHammer && Step<=Stage::ChapterTwoComplete;}
    /** First visible objective index for the current chapter. */
    inline int JournalFirst(Stage Step) {return IsChapterTwo(Step)?static_cast<int>(Stage::LearnHammer):0;}
    /** Exclusive upper objective index; completion screens are not objectives. */
    inline int JournalEnd(Stage Step) {return IsChapterTwo(Step)?LastStage:Objectives;}
    /** Number of completed objectives in the visible chapter. */
    inline int JournalProgress(Stage Step) {
        return std::clamp(static_cast<int>(Step),JournalFirst(Step),JournalEnd(Step))-JournalFirst(Step);
    }
    /** Milestones requiring the player's physical return to the mentor. */
    inline bool NeedsMentor(Stage Step) {
        return Step==Stage::MeetMentor || Step==Stage::Report || Step==Stage::Complete || Step==Stage::ReportWorkshop;
    }

    /** Readable journal name for each valid objective. */
    inline const char* Title(Stage Step)
    {
        switch(Step) {
            case Stage::MeetMentor:return "A stranger in the valley";
            case Stage::Gather:return "Gifts of the forest";
            case Stage::CraftRope:return "First lesson: rope";
            case Stage::CraftCap:return "A cap of your own";
            case Stage::EquipCap:return "Ready for the road";
            case Stage::BuildFloor:return "A place to call home";
            case Stage::Report:return "Return to the mentor";
            case Stage::Complete:return "Chapter I complete";
            case Stage::LearnHammer:return "The craft of stone";
            case Stage::CraftHammer:return "A tool of your own";
            case Stage::EquipHammer:return "Ready to work";
            case Stage::BuildWorkshop:return "A place for craftsmen";
            case Stage::ReportWorkshop:return "Return to the mentor";
            case Stage::ChapterTwoComplete:return "Chapter II complete";
            default:return "Unknown objective";
        }
    }

    /** Brief instructions for the tracker; details appear in the mentor dialogue. */
    inline const char* Objective(Stage Step)
    {
        switch(Step) {
            case Stage::MeetMentor:return "Find the mentor and press E.";
            case Stage::Gather:return "Collect and carry 6 wood and 6 bark.";
            case Stage::CraftRope:return "I: craft one rope (2 bark).";
            case Stage::CraftCap:return "Craft a cap (2 bark + rope).";
            case Stage::EquipCap:return "Select the cap, press F to wear it.";
            case Stage::BuildFloor:return "B: place a wood floor (3 wood).";
            case Stage::Report:return "Return to the mentor and press E.";
            case Stage::Complete:return "Talk to the mentor to begin Chapter II.";
            case Stage::LearnHammer:return "I: page 3, right-click Stone hammer.";
            case Stage::CraftHammer:return "Craft a hammer (2 stone, branch, rope).";
            case Stage::EquipHammer:return "Equip your hammer in Utility (F).";
            case Stage::BuildWorkshop:return "B/C: Workshop (8 wood, 4 stone).";
            case Stage::ReportWorkshop:return "Return to the mentor and press E.";
            case Stage::ChapterTwoComplete:return "Workshop lesson complete. Explore freely.";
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
            case Stage::ChapterTwoComplete:return "You are ready to help the settlement. More journeys await.";
            default:return "";
        }
    }

    /** Names requirements in the journal and disabled recipe rows. */
    inline const char* SkillName(Skill Type)
    {
        switch(Type) {
            case Skill::Gathering:return "Gathering";
            case Skill::FiberCraft:return "Fiber crafting";
            case Skill::Tailoring:return "Tailoring";
            case Skill::Construction:return "Construction";
            case Skill::AdvancedCraft:return "Advanced crafting";
            default:return "Unavailable";
        }
    }

    /** One centralized knowledge requirement per existing crafting recipe. */
    inline Skill RequiredForRecipe(int Index)
    {
        if(Index<0 || Index>=SurvivalEquipment::Recipes) return Skill::Count;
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
            return Target>=Stage::MeetMentor && Target<Stage::ChapterTwoComplete && Target!=Stage::Complete && Step>Target;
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
            if(CurrentMode!=Mode::Story || Step!=Stage::Gather) return false;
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
            if(Step==Stage::BuildFloor && Type==SurvivalBuild::Piece::Floor) {Step=Stage::Report;return true;}
            if(Step==Stage::BuildWorkshop && Type==SurvivalBuild::Piece::Workshop) {Step=Stage::ReportWorkshop;return true;}
            return false;
        }
    };
}

