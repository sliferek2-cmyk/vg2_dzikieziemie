#include "SurvivalFieldUI.h"
#include "SurvivalMapSelection.h"
#include <cassert>
#include <cstdio>
using namespace DzFieldUI;
/** Check map bounds, north orientation and all shortcut centres. */
static void Geometry(){
    assert(MapCoord(-50000,5)==5 && MapCoord(50000,5)==515 && MapCoord(0,5)==260);
    for(int I=0;I<10;I++){
        assert(MapCoord(DzValley::Hub(I),2)==I*52+26);
        assert(MapCoord(-DzValley::Hub(I),2)==(9-I)*52+26);
    }
    for(int I=1;I<=8;I++){
        assert(SlotCenter(I)==-SlotCenter(9-I));
        if(I>1)assert(SlotCenter(I)-SlotCenter(I-1)>=104);
    }
}
/** Offer previews must not mutate balances or allow unavailable transactions. */
static void Market(){
    Town T; Sites B; Model Pack;
    T.Boards=8;T.Coins=10;T.Stock[1]=6;
    assert(!Offer(T,B,Action::Buy));
    B.Add(Piece::Storage);
    assert(!Offer(T,B,Action::Sell));
    B.Add(Piece::Market);
    assert(Offer(T,B,Action::Sell) && Offer(T,B,Action::Buy) && !Offer(T,B,Action::Recruit));
    assert(T.Apply(Action::Sell,1,Pack,B) && T.Boards==7 && T.Coins==12);
    assert(T.Apply(Action::Buy,1,Pack,B) && T.Coins==9 && T.Stock[1]==7);
    T.Coins=2;T.Boards=0;
    assert(!Offer(T,B,Action::Sell) && !Offer(T,B,Action::Buy));
    T.Coins=1000000;T.Boards=1;T.Stock[1]=960;
    assert(!Offer(T,B,Action::Sell) && !Offer(T,B,Action::Buy));
    for(int I=0;I<int(Action::Count);I++)assert(UsesGoods(I)==(I<2 || I==5));
}
/** Hit-test at 16:9, 4:3 and ultrawide, including borders and incompatible gear. */
static void Pointer(){
    for(float W:{1024.f,1280.f,1600.f,1920.f,2560.f}){
        const float H=W==1024?768.f:W==1280?720.f:W==1920?1080.f:900.f;
        const float S=std::min(W/1050,H/800);
        for(int I=0;I<100;++I){
            Mouse M{W/2+(I%10*52+26-400)*S,H/2+(I/10*52+26-280)*S,W,H};
            assert(M.Map()==I && MapSelection::Sector(DzValley::Hub(9-I/10),DzValley::Hub(I%10))==I);
        }
        const float B=std::min({W/950,H/860,1.2f});
        for(int K=1;K<=8;K++){
            Mouse M{W/2+SlotCenter(K)*B,H-54*B,W,H};
            assert(M.Belt()==K && M.Map()==-1);
        }
    }
    Mouse M{610,345,1600,900};
    assert(M.Map()==34 && M.Board(1050,800,400,280).In(208,156,52,52));
    M.X=1030;M.Y=465;assert(M.Map()==102);
    M.X=420;M.Y=298;assert(M.Market()==0);
    M.X=1110;assert(M.Market()==1);
    M.X=1240;M.Y=670;assert(M.Market()==2);
    M.X=622;M.Y=844;assert(M.Belt()==3);
    M.X=731;assert(M.Belt()==4);
    M.X=1087;assert(M.Belt()==7);
    M.X=800;M.Y=844;assert(!M.Belt() && M.Market()==-1);
    M.W=0;assert(M.Map()==-1 && !M.Belt());
    assert(Accept(1,{Item::Wood,1}) && !Accept(6,{Item::Wood,1}));
    assert(Accept(5,{Item::StoneAxe,1}) && !Accept(5,{Item::StonePickaxe,1}));
    assert(!Accept(1,{}) && !Accept(9,{Item::Water,1}));
}
/** Each edge stops at the last sector. Arrow previews do not automatically move the pin. */
static void Navigation(){
    assert(MapSelection::Sector(50000,-50000)==0 && MapSelection::Sector(-50000,50000)==99);
    for(int I=0;I<100;++I){
        for(int Dx:{-1,0,1})for(int Dy:{-1,0,1}){
            MapSelection M;
            M.Step(-1,I,Dx,Dy);
            const int X=I%10,Y=I/10;
            assert(M.Focus==(Y+Dy<0 || Y+Dy>9?Y:Y+Dy)*10+(X+Dx<0 || X+Dx>9?X:X+Dx));
            assert(M.Pin==-1);
        }
    }
    MapSelection M;
    M.Pointer(610,345);
    M.Toggle(34);
    M.Step(102,45,1,0);
    M.Pointer(610,345);
    assert(M.Preview(102)==35 && M.Pin==34);
    M.Toggle(M.Preview(102));
    assert(M.Pin==35);
    M.Pointer(612,346);
    assert(M.Preview(22)==22 && M.Pin==35);
    M.Step(22,45,0,-1);
    assert(M.Focus==12);
    for(int Invalid:{-1,100,103,104,105})M.Toggle(Invalid);
    assert(M.Pin==35);
    M.Toggle(35);
    assert(M.Pin==-1);
}
/** The last event stays put as new messages arrive. The tooltip has a separate lane. */
static void CombatLanes(){
    for(float W:{960.f,1024.f,1280.f,1600.f,1920.f,2560.f,3440.f}){
        const float H=W==1024?768.f:W==2560?900.f:W==3440?1440.f:W*9/16;
        const float B=std::min({1.2f,W/950,H/860});
        for(bool Hover:{false,true})for(int N=1;N<=3;N++){
            const auto L=Combat(W,H,Hover,N);
            assert(L.FirstRow>H/2 && 16+420*L.Scale<W/2);
            const float Last=L.FirstRow+(N-1)*CombatLayout::Step*L.Scale;
            assert(std::abs(Last-Combat(W,H,Hover,1).FirstRow)<.01f);
            assert(Last+CombatLayout::RowHeight*L.Scale<L.HintBottom-52);
            assert(L.HintBottom<H-(Hover?160:93)*B);
        }
    }
}
/** Run all test groups. */
int main(){Geometry();Market();Pointer();Navigation();CombatLanes();puts("PASS: projection, keyboard navigation, shortcuts, offers, rollback and combat lanes");}
