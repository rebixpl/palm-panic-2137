#pragma once
#include "game.hpp"
#include <atomic>

// The simulation writes targets once per frame. The audio thread owns all
// oscillator, filter and envelope state and never allocates or calls Cocoa.
struct EngineControls {
    atomic<float> pop{0},rpm{850},gas{0},speed{0},gain{0},air{0},landing{0};
    atomic<int> car{0};
    void set(const Game& g,bool active,bool talking){
        rpm=g.rpm;gas=g.load;speed=g.v;car=g.profile.car;
        air=g.flying?1.f:0.f;landing=g.landing;pop=g.exhaustPulse();
        gain=active&&g.mode==Race&&!g.mute?(talking?.52f:1.f)*(g.inside()?.81f:1.f):0.f;
    }
};
static_assert(atomic<float>::is_always_lock_free);
struct EngineSynth {
    static constexpr int sampleRate=48000;
    struct Motor {
        int cylinders;
        float bass,exhaust,intake,whine,roughness;
    };
    static constexpr Motor motors[]={
        {5,.74f,.91f,.38f,.06f,.16f}, // Volvo: uneven harmonics of a five-cylinder
        {4,.34f,.59f,.16f,.12f,.05f}, // Corolla: muted exhaust and electric whine
        {6,.51f,1.f,.53f,.13f,.10f},  // Chili: high-revving V6
        {4,1.f,.83f,.47f,.014f,.34f}  // bus: low diesel rumble
    };
    float rpm=850,load=0,speed=0,air=0,gain=0,landing=0,phase=0,turbine=0;
    float pop=0,boomPhase=0;
    float bassNoise=0,wind=0,hiss=0,exhaust=0,body=0,impact=0;
    uint32_t seed=2137;
    float noise(){
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
        return float(int32_t(seed))*(1.f/2147483648.f);
    }
    void render(const EngineControls& controls,float* dst,unsigned frames){
        const auto m=motors[controls.car.load()];
        const float targetGain=controls.gain,targetRPM=controls.rpm,targetGas=controls.gas;
        const float targetSpeed=controls.speed,targetAir=controls.air,targetHit=controls.landing,targetPop=controls.pop;
        if(targetGain==0&&gain<.00001f){fill_n(dst,frames,0.f);return;}
        for(unsigned j=0;j<frames;j++){
            rpm+=(targetRPM-rpm)*.00115f;
            load+=(targetGas-load)*.001f;gain+=(targetGain-gain)*.002f;
            speed+=(targetSpeed-speed)*.0008f;air+=(targetAir-air)*.00042f;
            landing+=(targetHit-landing)*(targetHit>landing?.0045f:.0006f);
            float rn=noise();
            bassNoise+=(rn-bassNoise)*.005f;
            wind+=(rn-wind)*.065f;hiss+=(rn-hiss)*.34f;
            // Each cycle covers two crank revolutions. Preserve phase on shifts.
            phase+=rpm/(120*sampleRate)*(1+.018f*bassNoise);
            if(phase>=1)phase-=1;
            turbine+=(165+.134f*rpm)/sampleRate;
            if(turbine>=1)turbine-=1;
            float crank=tau*phase;
            float firing=crank*m.cylinders+.06f*sinf(crank*2)+m.roughness*sinf(crank);
            float pulse=sinf(firing)+.43f*sinf(firing*2-.82f)+.22f*sinf(firing*3+.4f);
            float growl=sinf(crank*2)+.55f*sinf(crank*3+.6f);
            float combustion=pulse*m.exhaust*(1+m.roughness*sinf(crank*3))
                +m.bass*growl+m.intake*(hiss-wind)*(.73f+.6f*pulse);
            exhaust+=(combustion-exhaust)*(.073f+.075f*load);
            body+=(exhaust-body)*.027f;
            float motor=(exhaust*.66f+body*.54f+m.whine*load*sinf(tau*turbine))
                *(.031f+.047f*load)*(1-.29f*air);
            // Rolling noise gives way to air rush. Suspension settles with two
            // quiet, damped impacts, without triggering a boost sample.
            float roll=(wind*.048f+bassNoise*.16f)*(1-air);
            float rush=(wind-bassNoise)*(.035f+.122f*air);
            impact+=(bassNoise-impact)*.019f;
            float thud=(impact*2.7f+wind*.21f)*landing*landing;
            pop+=(targetPop-pop)*(targetPop>pop?.035f:.002f);
            boomPhase+=(63+93*pop+6*m.cylinders)/sampleRate;
            if(boomPhase>=1)boomPhase-=1;
            float crack=pop*(.168f*sinf(tau*boomPhase)+.38f*wind+pop*.25f*hiss);
            dst[j]=clamp((motor+crack+(roll+rush)*(speed/60)+thud)*gain,-.55f,.55f);
        }
    }
};
