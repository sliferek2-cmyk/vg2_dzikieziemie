#pragma once
/** Local play-test decisions. No actor, damage or simulation state is writable here. */
namespace DzTactics {
enum class Move { Wait, Approach, Retreat, Slash, Finish, Bash, Shield, Blade, Slip, Roll };
struct View {
    float distance,stamina,tell;
    bool free,prone,exposed,shield,canBash,canEvade,opening;
    int threats,nearby;
};
/** React to a visible tell, an opening or a vulnerable opponent. */
inline Move decide(const View& v){
    if(!v.free)return Move::Wait;
    if(!v.prone && v.shield && v.canBash && v.distance<142 && v.stamina>=42 &&
       v.tell>.29f && v.nearby<2)return Move::Bash;
    if(v.tell>=0 && v.distance<235){
        if(v.stamina<11)return Move::Retreat;
        if(v.canEvade && v.threats%5==2 && v.stamina>=34)
            return v.tell<=.23f?Move::Roll:Move::Wait;
        if(v.canEvade && v.threats%5==3 && v.stamina>=22)
            return v.tell<=.13f?Move::Slip:Move::Wait;
        if(v.stamina>=15 && (v.threats%5==1 || !v.shield))
            return v.tell<=.13f?Move::Blade:Move::Wait;
        return v.tell<=.17f || v.threats%5==4?Move::Shield:Move::Wait;
    }
    if(v.prone){
        if(v.distance>132)return Move::Approach;
        return v.exposed && v.stamina>=14?Move::Finish:Move::Wait;
    }
    if(v.stamina<14 || (v.stamina<24 && !v.opening && v.nearby<2))return Move::Retreat;
    if(v.distance>179)return Move::Approach;
    if(v.opening || v.nearby>1)return Move::Slash;
    if(v.shield && v.canBash && v.stamina>=36)
        return v.distance<=141?Move::Bash:Move::Approach;
    return Move::Slash;
}
}
