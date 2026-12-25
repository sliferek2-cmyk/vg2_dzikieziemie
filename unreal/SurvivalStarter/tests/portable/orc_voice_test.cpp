#include "SurvivalOrcActing.h"
#include <cassert>
#include <set>
#include <numeric>
using namespace DzVoice;
/** Check resonator decay, deterministic variation, phrase lengths, fade and sample bounds. */
static void synthesis(){
    assert(ramp(-1)==0 && ramp(.5f)==.5f && ramp(2)==1);
    Resonance band(450,90);assert(band.filter(1)>0);
    for(int i=0;i<5000;i++)band.filter(0);
    assert(std::abs(band.y)<.0001f);
    assert(speak(Call::Silent,0,1,1).empty() && speak(Call::Death,-1,1,1).empty());
    std::set<std::vector<int16_t>> unique;
    for(int rank=0;rank<3;rank++)for(Call c:{Call::Pain,Call::Death,Call::Roar}){
        auto pcm=speak(c,rank,5,1);
        assert(std::abs(float(pcm.size())/Rate-duration(c,rank))<.0001f);
        assert(envelope(c,-1,rank)==0 && envelope(c,duration(c,rank),rank)==0);
        assert(envelope(c,.19f,rank)>.4f);
        assert(pcm.front()==0 && std::abs(int(pcm.back()))<10);
        assert(pcm==speak(c,rank,5,1) && pcm!=speak(c,rank,6,1));
        assert(*std::max_element(pcm.begin(),pcm.end())>2000);
        unique.insert(pcm);
    }
    assert(unique.size()==9);
}
/** Drive a real facial state through a strike, interruption and death, mixing concurrent actors. */
static void encounter(){
    Recorder audio;
    audio.submit(-1,0,{1});assert(audio.tracks[0].empty() && audio.mix(0).empty());
    DzIron::Acting a;
    int count=0;
    for(int i=0;i<65;i++){
        a.step(.04f,i<10?82.f:i<20?44.f:0.f,i>=3 && i<10,i>=20,0);
        if(a.cue==Call::Silent)continue;
        assert((i==3 && a.cue==Call::Roar)||(i==10 && a.cue==Call::Pain)||(i==20 && a.cue==Call::Death));
        audio.submit(i,0,speak(a.cue,0,++count,1));
    }
    assert(count==3 && a.face.jaw<.15f);
    audio.submit(10,1,speak(Call::Pain,1,2,1));
    audio.submit(10,2,speak(Call::Roar,2,2,1));
    auto pcm=audio.mix(65);assert(pcm.size()==65*PerFrame*2);
    assert(std::all_of(pcm.begin(),pcm.begin()+6*PerFrame,[](int v){return v==0;}));
    assert(*std::max_element(pcm.begin(),pcm.end())<32000);
    assert(*std::min_element(pcm.begin(),pcm.end())<-5000);
}
/** Run unit tests and the synchronized encounter. */
int main(){synthesis();encounter();}
