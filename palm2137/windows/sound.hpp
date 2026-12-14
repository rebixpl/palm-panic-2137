#pragma once
#include <xaudio2.h>
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#include "minimp3.h"

struct Sound {
    struct Clip {
        vector<int16_t> pcm;
        IXAudio2SourceVoice* voice=nullptr;
        bool looping=false;
        void stop(){
            if(!voice)return;
            voice->Stop();voice->FlushSourceBuffers();
        }
        void play(float volume,bool restart=true){
            if(!voice)return;
            voice->SetVolume(volume);
            if(restart)stop();
            XAUDIO2_VOICE_STATE state{};voice->GetState(&state,XAUDIO2_VOICE_NOSAMPLESPLAYED);
            if(!restart&&state.BuffersQueued)return;
            XAUDIO2_BUFFER buf{};
            buf.AudioBytes=UINT32(pcm.size()*sizeof(int16_t));
            buf.pAudioData=reinterpret_cast<BYTE*>(pcm.data());
            buf.Flags=XAUDIO2_END_OF_STREAM;
            if(looping)buf.LoopCount=XAUDIO2_LOOP_INFINITE;
            voice->SubmitSourceBuffer(&buf);voice->Start();
        }
    };
    ComPtr<IXAudio2> engine;
    IXAudio2MasteringVoice* output=nullptr;
    static constexpr int motor=98;
    Clip clips[chapterAudio+size(chapterLines)];
    int speaker=-1,loop=-1;
    bool paused=false;
    void load(int i,string name,bool repeat=false){
        auto path="audio/"+name+".mp3";
        ifstream input(path,ios::binary);
        vector<uint8_t> bytes((istreambuf_iterator<char>(input)),{});
        Clip& clip=clips[i];clip.looping=repeat;
        mp3dec_t decoder{};mp3dec_init(&decoder);
        int rate=0,channels=0;
        for(size_t pos=0;pos<bytes.size();){
            mp3dec_frame_info_t frame{};
            int16_t pcm[MINIMP3_MAX_SAMPLES_PER_FRAME];
            int count=mp3dec_decode_frame(&decoder,bytes.data()+pos,int(bytes.size()-pos),pcm,&frame);
            if(frame.frame_bytes<=0)break;
            pos+=frame.frame_bytes;
            if(!count)continue;
            if(rate&&(rate!=frame.hz||channels!=frame.channels))throw runtime_error(path);
            rate=frame.hz;channels=frame.channels;
            clip.pcm.insert(clip.pcm.end(),pcm,pcm+count*channels);
        }
        if(clip.pcm.empty())throw runtime_error("Brak nagrania: "+path);
        if(!output)return;
        WAVEFORMATEX fmt{};
        fmt.wFormatTag=WAVE_FORMAT_PCM;fmt.nChannels=WORD(channels);
        fmt.nSamplesPerSec=rate;fmt.wBitsPerSample=16;fmt.nBlockAlign=WORD(2*channels);
        fmt.nAvgBytesPerSec=rate*fmt.nBlockAlign;
        check(engine->CreateSourceVoice(&clip.voice,&fmt),path.c_str());
    }
    Sound(){
        if(SUCCEEDED(XAudio2Create(engine.GetAddressOf()))&&FAILED(engine->CreateMasteringVoice(&output)))output=nullptr;
        for(int i=0;i<int(size(speech));i++)load(i,to_string(i));
        int fx=Loot;
        for(auto name:{"loot","goose","turbo","bonk","beep","jet","win","radio","reactor","boom","alarm"})load(fx++,name);
        for(int i=0;i<int(size(chapterLines));i++)load(chapterAudio+i,"astra"+to_string(i));
        load(Disco,"disco",true);load(Squirt,"squirt");load(Files,"file");load(Surf,"surf",true);
        load(motor,"motor",true);load(91,"slide",true);load(92,"sunset",true);load(93,"night",true);
    }
    ~Sound(){
        for(auto& c:clips)if(c.voice)c.voice->DestroyVoice();
        if(output)output->DestroyVoice();
    }
    void update(Game& g,bool active){
        if(!output){g.audio.clear();return;}
        bool freeze=!active||g.mode==Paused;
        if(paused!=freeze){
            paused=freeze;
            if(freeze)engine->StopEngine();else engine->StartEngine();
        }
        if(freeze){g.audio.clear();return;}
        output->SetVolume(g.mute?0.f:1.f);
        if(speaker>=0&&speaker!=g.talk&&!(g.astra()&&speaker==chapterAudio+g.dub&&g.radio>0)){clips[speaker].stop();speaker=-1;}
        for(int i:g.audio){
            if(i==99||i<int(size(speech))||i>=chapterAudio){
                if(speaker>=0)clips[speaker].stop();
                speaker=-1;
                if(i==99){for(int j=Loot;j<=Alarm;j++)clips[j].stop();continue;}
                speaker=i;if(i<chapterAudio)clips[Click].play(.11f);
            }
            clips[i].play((i<int(size(speech))||i>=chapterAudio)?.99f:i==Click?.14f:i==Win?.37f:i==Reactor?.089f:i==Boom?.36f:i==Alarm?.44f:.55f);
        }
        g.audio.clear();
        bool talking=g.radio>0;
        int next=g.station==2?-1:g.mode==Garage?Sunset:g.map==5||g.map==11?Disco:g.map==9?Sunset:g.map==2||g.map>=6?Night:Sunset;
        if(loop!=next){if(loop>=0)clips[loop].stop();loop=next;}
        if(loop>=0)clips[loop].play(talking?.108f:.305f,false);
        if(g.sailing()&&g.mode==Race&&g.v>2)clips[Surf].play((talking?.09f:.25f)*min(1.f,g.v/36),false);
        else clips[Surf].stop();
        if(g.mode==Race&&!g.walking()&&!g.astra()){
            clips[motor].voice->SetFrequencyRatio(clamp(.65f+g.v*.014f+fmodf(g.v,14.f)*.018f,.6f,1.98f));
            clips[motor].play(talking?.16f:.32f,false);
        }else clips[motor].stop();
        if(g.mode==Race&&g.charge>0)clips[91].play(.19f,false);else clips[91].stop();
    }
};
