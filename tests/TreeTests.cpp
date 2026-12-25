/** Test the production chart layout without requiring an Unreal graphics device. */
#include <cassert>
#include <cstdio>
#include <string>
#include <iostream>
#include <vector>
#define TEXT(x) x
using TCHAR=char;
struct FLinearColor {
    FLinearColor(float,float,float,float=1){}
    static const FLinearColor White;
};
const FLinearColor FLinearColor::White(1,1,1);
struct FString:std::string {
    using std::string::string;
    /** Preserve production text formatting for label assertions. */
    template<class... T> static FString Printf(const char* F,T... Args){
        char B[512];std::snprintf(B,sizeof B,F,Args...);return B;
    }
};
#include "SurvivalTreeView.h"
/** Record geometry and enforce design-space bounds on every traversal. */
struct Probe {
    int lines=0,nodes=0,labels=0;
    bool art=false;
    void Backdrop(){art=true;}
    void Icon(int I,float X,float Y,float S,FLinearColor){
        assert(I>=0 && I<30 && X>=S/2 && X+S/2<=1600 && Y>=S/2 && Y+S/2<=900);
        if(I<24 && S>35)++nodes;
    }
    void Bar(float X,float Y,float W,float H,FLinearColor){assert(X>=0 && Y>=0 && X+W<=1600 && Y+H<=900);}
    void Line(float,float,float,float,FLinearColor,float){++lines;}
    void Text(const FString& S,float X,float Y,float Size,FLinearColor,int=0,int=0,float=0){
        assert(!S.empty() && X>=0 && X<=1600 && Y>=0 && Y+Size<=900);++labels;
    }
};
/** All combinations of page, branch, inspected tier and starting knowledge. */
int main(){
    SurvivalStory::Model Story;
    SurvivalInventory::Model Pack;
    Story.Begin();
    DzHero::Progress P;
    // Leave room for the label plus the full 132-pixel selection halo.
    for(const auto& Path:DzTree::Nodes){
        assert(Path[2].Y-125>124 && Path[2].Y-92+22<Path[2].Y-66);
    }
    // Check inverse layout at native, scaled, pillarboxed and letterboxed sizes.
    for(const auto& WH:std::vector<std::pair<int,int>>{{1600,900},{1280,720},{2560,1080},{1024,768},{3840,2160}}){
        auto [W,H]=WH;
        const float S=std::min(W/1600.f,H/900.f);
        for(int I=0;I<4;++I)for(int J=0;J<5;++J){
            auto At=DzTree::Nodes[I][J];
            assert(DzTree::Hit(DzTree::ToBoard(W*.5f+(At.X-800)*S,H*.5f+(At.Y-450)*S,W,H))==5*I+J);
            assert(DzTree::Hit({At.X+47,At.Y})==DzTree::Outside);
        }
    }
    assert(DzTree::Hit(DzTree::ToBoard(10,10,0,0))==DzTree::Outside);
    assert(DzTree::Hit({1108,705})==DzTree::SpendButton);
    assert(DzTree::Hit({800,850})==DzTree::PageButton);
    assert(DzTree::Hit({890,850})==DzTree::CloseButton);
    assert(DzTree::Hit({1090,780})==DzTree::Outside);
    int Frames=0;
    for(int Phase=0;Phase<3;Phase++){
        if(Phase==1){Story.Talk(Pack);P.Practice[0]=10;}
        if(Phase==2){P.Practice[0]=150;assert(P.Train(0) && P.Train(0));}
        for(int Traits:{0,1,2})for(int I=0;I<4;I++)for(int J=-1;J<5;J++){
            DzTree::Page Page{P,Story,I,Traits,J};
            Probe B;DzTree::Render(B,Page);
            assert(B.art && B.nodes==23 && B.lines==120 && B.labels>=23);
            assert(Page.Focus()>=0 && Page.Focus()<5);
            assert(Page.Points()==(Traits==2?P.Budget(I):(!Traits && I<3?P.Rank(I)-P.Talents[I]:P.Free())));
            assert(DzTree::Current(P,I,Traits,J)==(J<0 || J==DzTree::Next(P,I,Traits)));
            if(!Phase)assert(!Page.Ready());
            if(Phase==1 && !Traits && I==0) assert(Page.Ready()==(J==-1 || J==0));
            if(Phase==2 && !Traits && I==0 && J>=0 && J<2) assert(!Page.Ready() && Page.Hint().find("znasz")!=std::string::npos);
            ++Frames;
        }
    }
    for(int Traits:{0,1,2})for(int I=0;I<4;++I)for(int J=0;J<5;++J){
        DzTree::Page V{P,Story,I,Traits,J,DzTree::Nodes[I][J],I*5+J};
        Probe B;DzTree::Render(B,V);
        assert(B.lines==135 && B.labels>=25);
    }
    P.Attributes[0]=2;
    P.Study[4][0]=80;P.Study[4][1]=30;
    DzTree::Page Grip{P,Story,0,1,1};
    assert(Grip.Effect().find("+13%")!=std::string::npos && P.Mastery(4,1)==3);
    assert(P.StrikePower(100,false,100,100)>112.99f);
    std::cout<<"PASS: "<<Frames<<" tree states, purchase guard, captions, icons, edges and bounds\n";
}
