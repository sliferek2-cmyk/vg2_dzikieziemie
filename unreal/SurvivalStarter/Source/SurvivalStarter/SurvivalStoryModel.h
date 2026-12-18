#pragma once
namespace DzWorld { struct Codec; }
#include "SurvivalInventoryModel.h"
#include "SurvivalEquipmentModel.h"
#include "SurvivalBuildModel.h"

namespace SurvivalStory
{
    /** Session-only mode; sandbox cannot be reversed without restarting play. */
    enum class Mode { Uninitialized, Story, Sandbox };
    /** Stable linear chapter milestones; the final stage is terminal. */
    enum class Stage : int { MeetMentor, Gather, CraftRope, CraftCap, EquipCap, BuildFloor, Report, Complete };
    /** Knowledge is derived from completed milestones, not from consumable rewards. */
    enum class Skill : int { Gathering, FiberCraft, Tailoring, Construction, AdvancedCraft, Count };
    constexpr int Objectives=static_cast<int>(Stage::Complete);
    constexpr int WoodGoal=6, BarkGoal=6;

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
            case Stage::Complete:return "Advanced crafting unlocked. Right-click recipes to study.";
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
            case Stage::Complete:return "Well done. Craft new tools and explore; beyond the valley lie ancient ruins.";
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
            return Target>=Stage::MeetMentor && Target<Stage::Complete && Step>Target;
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
                case Skill::AdvancedCraft:return Step==Stage::Complete;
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
            Learned[Index]=true; return true;
        }
        /** Construction is taught after clothing preparation. */
        bool AllowsBuild() const {return Knows(Skill::Construction);}
        /** Current holdings, not repeated drop/pickup events, satisfy the gathering goal. */
        bool ObserveGathering(const SurvivalInventory::Model& Pack) {
            if(CurrentMode!=Mode::Story || Step!=Stage::Gather) return false;
            if(Pack.Count(SurvivalInventory::Item::Wood)<WoodGoal || Pack.Count(SurvivalInventory::Item::Bark)<BarkGoal) return false;
            Step=Stage::CraftRope; Learned[0]=true; return true;
        }
        /** Initial and final conversation advance exactly once; other visits are advice. */
        bool Talk(const SurvivalInventory::Model& Pack) {
            if(CurrentMode!=Mode::Story) return false;
            if(Step==Stage::MeetMentor) {Step=Stage::Gather; ObserveGathering(Pack); return true;}
            if(Step==Stage::Report) {Step=Stage::Complete; return true;}
            return false;
        }
        /** Receives only successful crafting transactions from the inventory. */
        bool Crafted(int Recipe) {
            if(CurrentMode!=Mode::Story) return false;
            if(Step==Stage::CraftRope && Recipe==0) {Step=Stage::CraftCap;Learned[3]=true;return true;}
            if(Step==Stage::CraftCap && Recipe==3) {Step=Stage::EquipCap;return true;}
            return false;
        }
        /** Receives only successful equipment transactions. */
        bool Equipped(SurvivalInventory::Item Type) {
            if(CurrentMode!=Mode::Story || Step!=Stage::EquipCap || Type!=SurvivalInventory::Item::Cap) return false;
            Step=Stage::BuildFloor;return true;
        }
        /** Receives only successful paid construction placement transactions. */
        bool Built(SurvivalBuild::Piece Type) {
            if(CurrentMode!=Mode::Story || Step!=Stage::BuildFloor || Type!=SurvivalBuild::Piece::Floor) return false;
            Step=Stage::Report;return true;
        }
    };
}
