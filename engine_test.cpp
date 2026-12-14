#include "engine.h"
#include <cassert>
#include <cstdio>

struct Fake {
    S out=L"a";
    Audio::Inputs roles{L"old",L"old",L"old"};
    bool available=true;
    S current(EDataFlow){return out;}
    Audio::Inputs inputs(){return roles;}
    bool setMic(const S& id,const S&){
        if(!available)return false;
        roles.fill(id);return true;
    }
};
void tests(){
    Fake f; Engine e;
    e.bindings[0]={{L"a",{}},{L"1",{}}};e.bindings[1]={{L"b",{}},{L"2",{}}};
    e.observe(L"a",f.roles);e.ready=true;
    assert(!e.observe(L"a",f.roles));
    assert(e.run(f)==Engine::Idle);
    for(int i=0;i<10000;i++){
        f.out=i%2?L"a":L"b";
        assert(e.observe(f.out,f.roles));
        assert(e.run(f)==Engine::Success);
        assert(Audio::matches(f.roles,i%2?L"1":L"2"));
        assert(!e.observe(f.out,f.roles));
    }
    f.roles.fill(L"external");
    assert(!e.observe(L"a",f.roles));
    assert(!e.observe(L"third",f.roles));
    assert(Audio::matches(f.roles,L"external"));
    e.paused=true;assert(!e.observe(L"a",f.roles));e.paused=false;
    assert(!e.observe(L"a",f.roles));
    assert(e.observe(L"a",f.roles,true));f.available=false;
    for(int i=0;i<3;i++)assert(e.run(f)==Engine::Retry);
    assert(e.run(f)==Engine::Failed);assert(Audio::matches(f.roles,L"external"));
    assert(e.observe(L"a",f.roles,true));assert(e.run(f)==Engine::Retry);
    f.roles.fill(L"manual");assert(e.run(f)==Engine::Idle);
    f.available=true;assert(e.observe(L"a",f.roles,true));f.out=L"b";assert(e.run(f)==Engine::Idle);
    assert(e.observe(L"b",f.roles));assert(e.run(f)==Engine::Success);
    f.roles[2]=L"external";assert(!e.observe(L"b",f.roles));
    assert(e.observe(L"b",f.roles,true));assert(e.run(f)==Engine::Success);
    puts("PASS 10000 switches; startup, manual override, paused, third device, retries, failure, stale switch, communication-only mismatch");
}
int main(){ tests(); return 0; }
