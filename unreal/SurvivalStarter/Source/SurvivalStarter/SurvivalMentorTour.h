#pragma once
#include <algorithm>
#include <cmath>

namespace SurvivalMentor {
    enum class Task { Welcome, Travel, Inspect, Watch, Talk };
    /** One trip out and back. Stop 0 is the actual spawn, not a world-space constant. */
    struct Tour {
        int Stop=0,Direction=1;
        double Pause=1.9,Attention=0.,Reply=0.,Clock=0.,Distance=0.;
        bool Nearby=false;
        Task Action=Task::Welcome;
        void Greet(){ Reply=4.; }
        void Arrive(int Point){
            Stop=Point;
            Pause=Stop==0?3.8:Stop==2?3.5:Stop==1?.25:2.7;
        }
        /** Backtrack along the last safe segment if construction blocks the trail. */
        void Reverse(){
            Stop+=Direction;
            Direction=-Direction;
            Pause=.5;
        }
        int Next() const { return Stop+Direction; }
        void Update(double Dt,double Range,bool Looking,bool ShortTrip){
            Clock+=Dt;
            if(!Nearby && Range<=205.){ Nearby=true;Attention=3.5; }
            if(Range>248.) Nearby=false;
            Reply=std::max(0.,Reply-Dt);
            Attention=std::max(0.,Attention-Dt);
            if(Reply>0. || (Nearby && (Attention>0. || (Looking && Range<=212.)))){
                Action=Task::Talk;
                return;
            }
            Pause=std::max(0.,Pause-Dt);
            if(Pause>0.){
                Action=Stop==0?Task::Welcome:Stop==2?Task::Inspect:Task::Watch;
                return;
            }
            if(Stop==0) Direction=1;
            if(Stop>=(ShortTrip?2:4)) Direction=-1;
            Action=Task::Travel;
        }
    };

    /** A 106 cm stride. During support the planted foot moves back at travel speed. */
    struct Stride {double Forward,Lift;};
    inline Stride Step(double Distance){
        const double Phase=std::fmod(Distance,106.)/53.;
        if(Phase<=1.) return {26.5-53.*Phase,0.};
        const double T=Phase-1.;
        return {53.*(T*T*(3.-2.*T)-.5),9.*std::sin(T*3.14159265359)};
    }

    /** Two 40 cm segments share the ankle target. Positive knee flexion points forward. */
    struct Leg {double Thigh,Shin;};
    inline double HipDrop(double Distance,double Weight)
    {
        const double Reach=std::cos(Distance*3.14159265359/53.);
        return -Weight*Weight*(.75+4.65*Reach*Reach);
    }
    inline Leg SolveLeg(Stride Foot,double Weight,double Drop)
    {
        const double X=Foot.Forward*Weight,Z=80.+Drop-Foot.Lift*Weight;
        const double Axis=-std::atan2(X,Z);
        const double Flex=std::acos(std::clamp(std::hypot(X,Z)/80.,0.,1.));
        return {Axis-Flex,Axis+Flex};
    }
}
