#pragma once
#include "CoreMinimal.h"

/** Shared coordinates for the Canvas HUD and the player's viewport input. */
struct FDZPanel
{
    float S, X, Y;
    FDZPanel(float W,float H,bool Menu=false){
        S=FMath::Clamp(FMath::Min(H/(Menu?660.f:752.f),W/(Menu?850.f:1000.f)),.01f,1.8f);
        X=Menu?(W-800*S)/2:FMath::Max(16.f*S,(W-796*S)*.28f);
        Y=(H-(Menu?600:531)*S)*.5f;
    }
    /** Keep saved recipe ids independent of their icon order. */
    static int32 Recipe(int32 Page,int32 Slot){
        constexpr int32 Index[5][9]={{0,1,4,14,15,16,17,18,5},{19,3,20,21,22,23,24,2,25},{7,11,13,8,26,27,28,29,30},{6,9,10,12,31,32,33,34,35},{36,37,38,39,40,41,42,43,44}};
        return Page>=0 && Page<5 && Slot>=0 && Slot<9?Index[Page][Slot]:-1;
    }
    static int32 PageOf(int32 Id){
        for(int P=0;P<5;++P) for(int I=0;I<9;++I) if(Recipe(P,I)==Id) return P;
        return 0;
    }
    /** Hit regions use exactly the same origin and pitch as the catalogue. */
    int32 Row(float MX,float MY,int32 Page) const {
        const float A=(MX-X)/S,B=(MY-Y)/S;
        if(A>=410 && A<448 && B>=9 && B<47) return 110;
        for(int I=0;I<5;++I) if(A>=16+I*86 && A<99+I*86 && B>=57 && B<91) return 100+I;
        for(int I=0;I<7;++I) if(A>=16+I*62 && A<76+I*62 && B>=100 && B<137) return 120+I;
        for(int I=0;I<9;++I){
            const float DX=A-(16+I%3*144),DY=B-(149+I/3*110);
            if(DX>=0 && DX<136 && DY>=0 && DY<103) return Recipe(Page,I);
        }
        return -1;
    }

    /** Return the button hit or -1 for the rest of the pause screen. */
    int32 Button(float MX,float MY) const {
        const float A=(MX-X)/S,B=(MY-Y)/S;
        if(B<502 || B>=552) return -1;
        return A>=32 && A<388?0:A>=412 && A<768?1:-1;
    }
};
