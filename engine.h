#pragma once
#include "audio.h"
struct Engine {
    Pairs bindings{};
    S output, pending;
    Audio::Inputs baseline{};
    int attempt=0;
    bool ready=false,paused=false;
    void cancel(){pending.clear();attempt=0;}
    int index()const{
        if(!output.empty())for(int i=0;i<2;i++)
            if(eq(output,bindings[i].out.id))return i;
        return -1;
    }
    bool observe(const S& out,const Audio::Inputs& now,bool force=false){
        if(eq(out,output) && !force){
            // A new input selection while waiting takes priority over automatic retries.
            if(!pending.empty())for(int i:{0,2})
                if(!now[i].empty() && !eq(now[i],baseline[i]) && !eq(now[i],pending) && !baseline[i].empty())cancel();
            return false;
        }
        output=out;cancel();
        int i=index();
        if(!ready || paused || i<0)return false;
        baseline=now;pending=bindings[i].in.id;
        if(Audio::matches(now,pending))cancel();
        return !pending.empty();
    }
    enum Result { Idle, Success, Retry, Failed };
    template<class A> Result run(A& audio){
        if(pending.empty() || !ready || paused)return Idle;
        if(!eq(audio.current(eRender),output)){cancel();return Idle;}
        observe(output,audio.inputs());
        if(pending.empty())return Idle;
        if(audio.setMic(pending,output)){
            cancel();return Success;
        }
        if(++attempt<4)return Retry;
        cancel();return Failed;
    }
};
