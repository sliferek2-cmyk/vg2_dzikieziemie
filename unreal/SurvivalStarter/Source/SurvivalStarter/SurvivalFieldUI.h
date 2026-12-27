#pragma once
#include "SurvivalMapSelection.h"
#include "SurvivalWorldModel.h"
#include "SurvivalValleyModel.h"

/** Portable presentation rules. The server remains the sole owner of trading decisions. */
namespace DzFieldUI {
using namespace DzWorld;
/** Project a world offset onto the inset map, keeping symbols inside the frame. */
inline float MapCoord(double Cm,float Radius){
    return std::clamp(float(260.+Cm*260./DzValley::Half),Radius,520.f-Radius);
}
/** Keep a gap between pack and equipment while preserving keyboard order. */
inline float SlotCenter(int Key){return (Key-4.5f)*104.f+(Key>4?14.f:-14.f);}
/** Keep the three newest armour messages above the hint, hover tooltip and belt. */
struct CombatLayout {
    float HintBottom,Scale,FirstRow;
    static constexpr float Step=30.f,RowHeight=27.f;
};
/** Share one lower edge between the regular HUD and combat, including recorded fights. */
inline CombatLayout Combat(float W,float H,bool Hover,int Rows){
    const float Belt=std::min({1.2f,W/950.f,H/860.f});
    const float Bottom=H-(Hover?170.f:104.f)*Belt;
    const float Scale=std::min({1.2f,W/1250.f,H/720.f});
    return {Bottom,Scale,Bottom-58.f-std::clamp(Rows,0,3)*CombatLayout::Step*Scale};
}
/** Compute the exact rejection or success from a disposable copy of the authoritative model. */
inline bool Offer(const Town& State,const Sites& Buildings,Action Choice){
    if(Choice!=Action::Sell && Choice!=Action::Buy)return false;
    Town Trial=State;
    Model Pack;
    return Trial.Apply(Choice,1,Pack,Buildings);
}
/** Material selection applies only to warehouse transfers and sowing. */
inline bool UsesGoods(int Choice){
    return Choice==int(Action::Deposit) || Choice==int(Action::Withdraw) || Choice==int(Action::Sow);
}
/** Convert viewport pixels into chapter-local coordinates using the actual render transforms. */
struct Mouse {
    float X,Y,W,H;
    /** Test half-open bounds so shared edges dispatch exactly once. */
    bool In(float L,float T,float Width,float Height) const {
        return X>=L && X<L+Width && Y>=T && Y<T+Height;
    }
    /** Inverse scale and translation of a centred board. */
    Mouse Board(float Width,float Height,float Cx,float Cy) const {
        const float S=std::min(W/Width,H/Height);
        if(S<=0)return {-1,-1,0,0};
        return {(X-W*.5f)/S+Cx,(Y-H*.5f)/S+Cy,W,H};
    }
    /** Terrain points start at 1000, legend icons 100..103 and close 104. */
    int Map() const {
        if(!In(0,0,W,H))return -1;
        const auto P=Board(1050,800,400,280);
        if(P.In(0,0,520,520))return MapSelection::Point(int(std::round(P.X)),int(std::round(P.Y)));
        if(P.In(542,229,270,120))return 100+int((P.Y-229)/30);
        if(P.In(542,534,270,44))return 104;
        if(P.In(544,493,281,30))return 105;
        return -1;
    }
    /** Offer cards select. Only the separate confirmation button authorizes a purchase. */
    int Market() const {
        if(!In(0,0,W,H))return -1;
        const auto P=Board(1160,760,540,335);
        for(int I=0;I<2;++I)if(P.In(39+511*I,131,491,155))return I;
        if(P.In(788,496,252,59))return 2;
        for(int I=0;I<4;++I)if(P.In(40+252*I,610,244,45))return I+3;
        return -1;
    }
    /** The belt is drawn at the same scale in the backpack and in world view. */
    int Belt() const {
        if(!In(0,0,W,H))return 0;
        const float S=std::min({1.2f,W/950.f,H/860.f});
        for(int K=1;K<=8;K++)if(In(W*.5f+(SlotCenter(K)-48)*S,H-93*S,96*S,77*S))return K;
        return 0;
    }
};
/** Verify compatibility before forwarding a drop to the usual inventory authority. */
inline bool Accept(int Key,const SurvivalInventory::Stack& Stack){
    return Key>=1 && Key<=8 && Stack.Count>0 && (Key<=4 ||
        SurvivalEquipment::CanEquipInSlot(Stack.Type,SurvivalEquipment::QuickGear(Key)));
}
}
