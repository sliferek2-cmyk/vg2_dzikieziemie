#pragma once
namespace DzWorld { struct Codec; }
#include <array>
#include <cmath>
#include <algorithm>

namespace SurvivalInventory
{
    /** Stable item identifiers; None is reserved for empty slots. */
    enum class Item : int { None=0, Food=1, Water=2, Wood=3, Stone=4, Bark=5, Branch=6, IronOre=7, CopperOre=8, Rope=9, Torch=10, StoneKnife=11, Cap=12, Tunic=13, Trousers=14, Boots=15, Gloves=16, Cloak=17, WoodenClub=18, WoodenShield=19, StoneAxe=20, StonePickaxe=21, WoodenSword=22, StoneSpear=23, HuntingBow=24, BattleAxe=25, WoodenStaff=26, StoneMace=27, Sling=28, StoneHammer=29, WoodenHoe=30, WoodenShovel=31, WovenHood=32, FiberVest=33, BarkSandals=34, Clay=35, Gold=36, OrcIron1=37, OrcIron2=38, OrcIron3=39, OrcHide1=40, OrcHide2=41, OrcHide3=42, OrcBronze1=43, OrcBronze2=44, OrcBronze3=45, LilyBlade=46, PineAxe=47, SunLance=48, SteppeHammer=49, FenSickle=50, RubyRapier=51, FrostAxe=52, AzureFork=53, ThornMace=54, AshBlade=55, PetalMail=56, PineMail=57, SunMail=58, SteppeMail=59, FenMail=60, RubyMail=61, FrostMail=62, AzureMail=63, ThornMail=64, AshMail=65, LilyBow=66, PineBow=67, SunBow=68, SteppeBow=69, FenBow=70, RubyBow=71, FrostBow=72, AzureBow=73, ThornBow=74, AshBow=75, WarChain=76, Fists=77, LilyShield=78, PineShield=79, SunShield=80, SteppeShield=81, FenShield=82, RubyShield=83, FrostShield=84, AzureShield=85, ThornShield=86, AshShield=87, ScoutHelm=88, ScoutChest=89, ScoutLegs=90, ScoutBoots=91, ScoutGloves=92, ScoutCape=93, RangerHelm=94, RangerChest=95, RangerLegs=96, RangerBoots=97, RangerGloves=98, RangerCape=99, BastionHelm=100, BastionChest=101, BastionLegs=102, BastionBoots=103, BastionGloves=104, BastionCape=105 };
    // Stable rank IDs. The recipe table maps habitat IDs into this progression.
    constexpr int HistoricalCount=12;
    constexpr int LastHistorical=286+6*HistoricalCount-1;
    constexpr int HistoricalClass(int suit){return suit>=0 && suit<HistoricalCount?(suit%6)/2:-1;}
    constexpr bool Harness(Item t){return int(t)>=88 && int(t)<=LastHistorical;}
    constexpr int Historical(Item t){return int(t)>=286 && int(t)<=LastHistorical?(int(t)-286)/6:-1;}
    constexpr Item HistoricalPart(int suit,int slot){
        return suit>=0 && suit<HistoricalCount && slot>=0 && slot<6?Item(286+6*suit+slot):Item::None;
    }
    inline constexpr const char* Houses[]={"Przeszywanica","Skóra łowcy","Miedziane łuski","Żelazna kolczuga","Stal rycerska","Złota gwardia",
        "Leśny łucznik","Wilczy zwiadowca","Brygantyna","Straż wschodu","Czarny rycerz","Gwardia Gryfa"};
    constexpr int HouseRank(int suit){constexpr int ranks[]={0,1,3,5,7,9,1,2,4,6,8,9};return suit>=0 && suit<HistoricalCount?ranks[suit]:-1;}
    constexpr int HarnessKind(Item t){return Historical(t)>=0?HistoricalClass(Historical(t)):Harness(t)?(int(t)-88)/6%3:-1;}
    constexpr int HarnessRank(Item t){return Historical(t)>=0?HouseRank(Historical(t)):Harness(t)?(int(t)-88)/18-1:-1;}
    constexpr int HarnessPart(Item t){return Harness(t)?(int(t)-88)%6:-1;}
    constexpr Item HarnessAt(int k,int p){return k>=0 && k<3 && p>=0 && p<6?Item(88+6*k+p):Item::None;}
    constexpr Item RegionalPart(int rank,int kind,int part){
        return rank>=0 && rank<10 && HarnessAt(kind,part)!=Item::None?
          Item(106+rank*18+kind*6+part):Item::None;
    }
    // Preserve the byte-sized Blueprint interface for generic icons and slot checks.
    constexpr Item BasePiece(Item t){return Harness(t)?HarnessAt(HarnessKind(t),HarnessPart(t)):t;}
    constexpr int SetBonus(int rank){return rank>=0 && rank<10?rank+1:0;}
    constexpr int Protection(Item t){
        constexpr int pts[][6]={{3,6,3,2,2,2},{5,10,5,3,3,2},{7,14,7,5,4,3}};
        return Harness(t)?pts[HarnessKind(t)][HarnessPart(t)]
            +(HarnessRank(t)+6-HarnessPart(t))/6:0;
    }
    inline const char* HarnessName(Item t){
        constexpr const char* names[]={
          "Kaptur tropiciela","Kaftan tropiciela","Nogawice tropiciela","Buty tropiciela","Karwasze tropiciela","Peleryna tropiciela",
          "Szyszak strażnika","Łuska strażnika","Nabiodrki strażnika","Nagolenniki strażnika","Rękawice strażnika","Płaszcz strażnika",
          "Hełm bastionu","Kirys bastionu","Nabiodrki bastionu","Sabatony bastionu","Rękawice bastionu","Płaszcz bastionu"};
        if(Historical(t)>=0){
            constexpr const char* parts[][6]={
                {"Czepiec","Przeszywanica","Pikowane nogawice","Trzewiki","Rękawice lniane","Opończa"},
                {"Kaptur","Kaftan łowcy","Skórzane nogawice","Buty łowcy","Karwasze","Peleryna"},
                {"Kapalin","Pancerz łuskowy","Nabiodrki","Nagolenniki","Zarękawia","Płaszcz kupca"},
                {"Szyszak","Kolczuga","Nogawice kolcze","Buty kolcze","Rękawice kolcze","Płaszcz straży"},
                {"Hełm garnczkowy","Kirys rycerski","Nakolanniki","Sabatony","Rękawice płytowe","Płaszcz rycerza"},
                {"Hełm z pióropuszem","Złocony kirys","Nabiodrki gwardii","Złocone sabatony","Rękawice gwardii","Płaszcz królewski"},
                {"Kaptur łucznika","Kaftan z pasem","Nogawice leśne","Buty łucznika","Ochraniacze","Peleryna liści"},
                {"Czapka z futrem","Kożuch zwiadowcy","Nogawice z futrem","Buty z futrem","Mankiety","Wilczy płaszcz"},
                {"Kapalin straży","Brygantyna nitowana","Taszkowe osłony","Trzewiki straży","Zarękawia","Opończa straży"},
                {"Szyszak wschodni","Zbroja lamelkowa","Osłony lamelkowe","Buty jeźdźca","Karwasze jeźdźca","Płaszcz jeźdźca"},
                {"Salada","Kirys żłobkowany","Gotyckie nakolanki","Sabatony rycerza","Rękawice rycerza","Czarny płaszcz"},
                {"Hełm Gryfa","Kirys Gryfa","Nakolanki Gryfa","Sabatony Gryfa","Szpony Gryfa","Skrzydła Gryfa"}};
            return parts[Historical(t)][HarnessPart(t)];
        }
        return Harness(t)?names[(int(t)-88)%18]:"";
    }
    constexpr bool LocalShield(Item i){return int(i)>=78 && int(i)<=87;}
    constexpr bool IsShield(Item i){return LocalShield(i) || i==Item::WoodenShield;}
    constexpr int ShieldRank(Item i){return LocalShield(i)?int(i)-78:-1;}
    constexpr Item ShieldAt(int r){return r>=0 && r<10?Item(78+r):Item::None;}
    constexpr int BlockBonus(Item i){return LocalShield(i)?10+5*ShieldRank(i):0;}
    constexpr int EnergySaving(Item i){return LocalShield(i)?4+3*ShieldRank(i):0;}
    constexpr int ParryMs(Item i){return LocalShield(i)?10+5*ShieldRank(i):0;}
    inline const char* ShieldName(Item i){
        constexpr const char* names[]={"Puklerz lilii","Sosnowa straż","Słońce brzeziny","Skrzydła stepu","Pawęż trzcin",
            "Rubinowa łza","Gwiazda szronu","Błękitny bastion","Korona cierni","Serce popiołu"};
        return LocalShield(i)?names[ShieldRank(i)]:"";
    }
    constexpr bool LocalBow(Item it){return int(it)>=66 && int(it)<=75;}
    constexpr bool IsBow(Item it){return LocalBow(it) || it==Item::HuntingBow;}
    constexpr Item BowAt(int rank){return Item(66+rank);}
    constexpr int BowRank(Item it){return LocalBow(it)?int(it)-66:-1;}
    constexpr int DrawBonus(Item it){return LocalBow(it)?5+2*BowRank(it):0;}
    inline const char* BowName(Item it){
        constexpr const char* names[]={"Łuk lilii","Łuk kniei","Łuk słońca","Łuk stepu","Łuk trzcin",
            "Łuk rubinowy","Łuk szronu","Łuk iglic","Łuk cierni","Łuk żaru"};
        return LocalBow(it)?names[BowRank(it)]:"";
    }
    constexpr bool LocalWeapon(Item it){return int(it)>=46 && int(it)<56;}
    constexpr bool LocalMail(Item it){return int(it)>=56 && int(it)<66;}
    constexpr int Grade(Item it){return LocalWeapon(it)?int(it)-46:LocalMail(it)?int(it)-56:-1;}
    constexpr Item WeaponAt(int rank){return Item(46+rank);}
    constexpr Item MailAt(int rank){return Item(56+rank);}
    constexpr int GuardPercent(Item it){return LocalMail(it)?8+3*Grade(it):0;}
    constexpr int PairPercent(Item it){return Grade(it)<0?0:5+2*Grade(it);}
    inline float PairStrike(Item weapon,Item armour,float damage){
        if(!LocalWeapon(weapon) || !LocalMail(armour) || Grade(weapon)!=Grade(armour))return damage;
        return damage*(1.f+.01f*PairPercent(weapon));
    }
    inline const char* LocalName(Item it){
        constexpr const char* names[]={
            "Ostrze lilii","Topór kniei","Złota pika","Młot stepu","Sierp moczarów",
            "Rubinowy rapier","Topór szronu","Trójząb iglic","Buława cierni","Głownia żaru",
            "Kirys płatków","Pancerz kory","Złota łuska","Miedziany kirys","Kaftan trzcin",
            "Rubinowa zbroja","Kirys szronu","Pancerz iglic","Zbroja cierni","Płyta popiołu"};
        return Grade(it)<0?"":names[int(it)-46];
    }
    /** Three contiguous condition levels per type. Both inventory and save files retain wear. */
    inline bool OrcGear(Item item){return int(item)>=37 && int(item)<=45;}
    /** Zero means no functional armour. */
    inline int Plates(Item item){return OrcGear(item)?1+(int(item)-37)%3:0;}
    /** Return the material index or -1 for other clothing. */
    inline int Alloy(Item item){return OrcGear(item)?(int(item)-37)/3:-1;}
    /** Absorb a portion of one landed hit. Executions bypass armour. */
    inline float Dent(Item& item,float hit,int stress=1){
        if(LocalMail(item) && hit>0 && stress>0)return std::min(hit,std::max(1.f,std::round(hit*(100-GuardPercent(item))*.01f)));
        if(!OrcGear(item) || hit<=0 || stress<=0)return hit;
        constexpr float guard[]={.25f,.12f,.18f};
        const float reduced=std::max(1.f,std::ceil(hit*(1-guard[Alloy(item)])));
        item=Plates(item)<=stress?Item::None:Item(int(item)-stress);
        return std::min(hit,reduced);
    }
    /** Weapon family is metadata; either equipped weapon slot accepts every weapon family. */
    enum class WeaponKind { None, Melee, Ranged };
    /** Classifies combat items independently from the slots they can occupy. */
    inline WeaponKind KindOfWeapon(Item Type) {
        if(LocalBow(Type))return WeaponKind::Ranged;
        if(LocalWeapon(Type))return WeaponKind::Melee;
        switch(Type) {
            case Item::StoneKnife:
            case Item::WoodenClub:
            case Item::WoodenSword:
            case Item::StoneSpear:
            case Item::WoodenStaff:case Item::StoneMace:
            case Item::WarChain:case Item::BattleAxe:return WeaponKind::Melee;
            case Item::Sling:return WeaponKind::Ranged;
            case Item::HuntingBow:return WeaponKind::Ranged;
            default:return WeaponKind::None;
        }
    }
    /** A combat item of any family can use any weapon slot. */
    inline bool IsWeapon(Item Type) {return KindOfWeapon(Type)!=WeaponKind::None;}
    constexpr int Slots = 12;
    constexpr int StackLimit = 20;
    constexpr int CapacityGrams = 30000;

    /** An empty stack always has None and quantity zero. */
    struct Stack { Item Type=Item::None; int Count=0; };

    /** Report actual gain. Treat a reserve rounding to 100 on the HUD as full. */
    inline float ServingGain(Item Type,float Hunger,float Thirst) {
        const float Current=Type==Item::Food?Hunger:Thirst;
        if((Type!=Item::Food && Type!=Item::Water) || !std::isfinite(Current) || Current<0 || Current>=99.5f) return 0;
        return std::min(Type==Item::Food?25.f:30.f,100.f-Current);
    }

    /** Returns the unit mass, or zero for an invalid item. */
    inline int UnitGrams(Item Type)
    {
        if(Harness(Type)){
            constexpr int mass[]={450,1250,850,650,350,450};
            if(Historical(Type)>=0){
                constexpr int grams[]={3200,4400,6800,8000,11200,12000,3600,4800,7200,8400,11600,12000};
                return mass[HarnessPart(Type)]*grams[Historical(Type)]/4000;
            }
            return mass[HarnessPart(Type)]*(HarnessKind(Type)+1);
        }
        if(LocalShield(Type))return 1600+80*ShieldRank(Type);
        if(LocalBow(Type))return 1300+60*BowRank(Type);
        if(LocalWeapon(Type))return 1050+90*Grade(Type);
        if(LocalMail(Type))return 1800+180*Grade(Type);
        if(OrcGear(Type)){
            constexpr int grams[]={3400,1400,2600};
            return grams[Alloy(Type)];
        }
        switch(Type) {
            case Item::Food: return 250;
            case Item::Water: return 500;
            case Item::Wood: return 1000;
            case Item::Stone: return 1500;
            case Item::Bark: return 300;
            case Item::Branch: return 500;
            case Item::IronOre: return 2200;
            case Item::CopperOre: return 1900;
            case Item::Rope: return 200;
            case Item::Torch: return 600;
            case Item::StoneKnife: return 450;
            case Item::Cap: return 150;
            case Item::Tunic: return 500;
            case Item::Trousers: return 450;
            case Item::Boots: return 900;
            case Item::Gloves: return 200;
            case Item::Cloak: return 700;
            case Item::WoodenClub: return 1200;
            case Item::WoodenShield: return 2400;
            case Item::StoneAxe: return 1500;
            case Item::StonePickaxe: return 1800;
            case Item::WoodenSword: return 1100;
            case Item::StoneSpear: return 1700;
            case Item::HuntingBow: return 900;
            case Item::BattleAxe: return 2100;
            case Item::WoodenStaff: return 850;
            case Item::StoneMace: return 1900;
            case Item::WarChain: return 1900;
            case Item::Sling: return 250;
            case Item::StoneHammer: return 1600;
            case Item::WoodenHoe: return 1000;
            case Item::WoodenShovel: return 1200;
            case Item::WovenHood: return 220;
            case Item::FiberVest: return 650;
            case Item::BarkSandals: return 350;
            case Item::Clay:return 600;
            case Item::Gold:return 100;
            default: return 0;
        }
    }

    /** Fixed-capacity backpack; integer grams avoid floating-point accumulation. */
    class Model
    {
        friend struct DzWorld::Codec;
        std::array<Stack, Slots> Data{};
    public:
        /** Safe lookup; returns an empty stack for an invalid index. */
        Stack Get(int Index) const { return Index>=0 && Index<Slots ? Data[Index] : Stack{}; }

        /** Calculates mass of all valid stacks. */
        int Weight() const {
            int Total=0;
            for (const auto& S:Data) Total+=UnitGrams(S.Type)*S.Count;
            return Total;
        }

        /** Counts all occupied slots. */
        int Used() const {
            int N=0; for(const auto& S:Data) if(S.Count>0) ++N; return N;
        }

        /** Adds as many items as fit; fills existing stacks before empty slots. */
        int Add(Item Type, int Quantity) {
            const int Mass=UnitGrams(Type);
            if(Mass<=0 || Quantity<=0) return 0;
            int Remaining=std::min(Quantity,(CapacityGrams-Weight())/Mass);
            const int Allowed=Remaining;
            for(auto& S:Data) {
                if(S.Type!=Type || Remaining==0) continue;
                const int N=std::min(Remaining,StackLimit-S.Count);
                S.Count+=N; Remaining-=N;
            }
            for(auto& S:Data) {
                if(S.Count!=0 || Remaining==0) continue;
                const int N=std::min(Remaining,StackLimit);
                S={Type,N}; Remaining-=N;
            }
            return Allowed-Remaining;
        }

        /** Removes only a valid available quantity, clearing an exhausted slot. */
        bool Remove(int Index,int Quantity) {
            if(Index<0 || Index>=Slots || Quantity<=0 || Data[Index].Count<Quantity) return false;
            auto& S=Data[Index]; S.Count-=Quantity;
            if(S.Count==0) S={};
            return true;
        }

        /** Commit one serving only if beneficial, alive and outside the double-click window. */
        float TakeServing(int Index,float Health,float Hunger,float Thirst,double Now,double& Ready) {
            if(!(Health>0) || !std::isfinite(Now) || Now<Ready) return 0;
            const auto Type=Get(Index).Type;
            const float Gain=ServingGain(Type,Hunger,Thirst);
            if(Gain<=0 || !Remove(Index,1)) return 0;
            Ready=Now+(Type==Item::Food?.8:.55);
            return Gain;
        }

        /** Sums a material across all stacks. */
        int Count(Item Type) const {
            int Total=0; for(const auto& S:Data) if(S.Type==Type) Total+=S.Count; return Total;
        }

        /** Removes a complete material bundle across slots, or nothing. */
        bool RemoveType(Item Type,int Quantity) {
            if(UnitGrams(Type)<=0 || Quantity<=0 || Count(Type)<Quantity) return false;
            for(int I=0;I<Slots && Quantity>0;++I) {
                if(Data[I].Type!=Type) continue;
                const int N=std::min(Quantity,Data[I].Count);
                Remove(I,N); Quantity-=N;
            }
            return true;
        }

        /** Consolidate duplicates outside the four fixed quick slots without reordering unlike stacks. */
        int MergeSpareStacks() {
            const int Before=Used();
            for(int I=4;I<Slots;++I) {
                if(!Data[I].Count) continue;
                for(int J=0;J<I && Data[I].Count;++J)
                    if(Data[J].Type==Data[I].Type) Move(I,J);
            }
            return Before-Used();
        }

        /** Splits half a stack into the first empty slot without changing total mass. */
        bool Split(int Index) {
            if(Index<0 || Index>=Slots || Data[Index].Count<2) return false;
            for(auto& S:Data) if(S.Count==0) {
                const int N=Data[Index].Count/2;
                S={Data[Index].Type,N}; Data[Index].Count-=N; return true;
            }
            return false;
        }

        /** Moves a stack, swaps unlike items, or merges like items up to the cap. */
        bool Move(int From,int To) {
            if(From<0 || From>=Slots || To<0 || To>=Slots || From==To || Data[From].Count==0) return false;
            auto& A=Data[From]; auto& B=Data[To];
            if(A.Type==B.Type) {
                const int N=std::min(A.Count,StackLimit-B.Count);
                if(N==0) return false;
                B.Count+=N; A.Count-=N; if(A.Count==0) A={};
            } else std::swap(A,B);
            return true;
        }
    };
}
