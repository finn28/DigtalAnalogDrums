#include "live_control.h"
#include <cassert>
#include <string>
#include <vector>
struct Fake {
    std::array<float,24> volts{};
    std::vector<std::string> replies;
    std::vector<test::Drum> drums;
    void write_dac(unsigned n,float v){volts[n-1]=v;}
    void switch_pin(unsigned,bool){}
    void pulse(test::Drum d,unsigned){drums.push_back(d);}
    void reply(const char* s){replies.emplace_back(s);}
};
int main(){
    Fake f;live::Control<Fake> c(f);c.init(0);
    auto cmd=[&](const char* s,uint64_t t=0){char b[128];std::strcpy(b,s);c.command(b,t);};
    assert(f.volts[7]==test::fm_volume&&f.volts[5]==test::mute_voltage);
    c.tick(4999);assert(f.drums.empty());c.tick(5000);assert(f.drums.size()==1);
    cmd("set fm_pitch 2.25");assert(f.volts[20]==2.25f);
    cmd("set dac21 1.4");assert(f.volts[20]==1.4f);
    cmd("set fm_pitch nan");assert(f.volts[20]==1.4f);
    cmd("set fm_pitch 7");assert(f.volts[20]==1.4f);
    cmd("set snare_volume 0.1");assert(f.volts[6]==test::mute_voltage);
    cmd("select snare");assert(f.volts[6]==0.1f&&f.volts[7]==test::mute_voltage);
    c.tick(10000);assert(f.drums.size()==1);
    cmd("hit");assert(f.drums.size()==2&&f.drums.back()==test::Drum::Snare);
    cmd("auto all",10000);cmd("interval 5000",10000);
    for(unsigned i=0;i<12;++i)c.tick(15000+5000*i);
    for(unsigned i=0;i<12;++i) assert(f.drums[i+2]==test::sequence[i/4]);
    cmd("stop");c.tick(9999999);assert(f.drums.size()==14);
    cmd("defaults");assert(f.volts[20]==test::fm_pitch);
    cmd("set free_vca 5");assert(f.volts[23]==test::free_vca);
    cmd("list");assert(f.replies.back()=="END");
    live::Line line;int calls=0;for(char x:std::string("help\r\n"))line.feed(x,[&](char* p){assert(std::strcmp(p,"help")==0);++calls;});assert(calls==1);
    for(int i=0;i<200;++i)line.feed('a',[](char*){assert(false);});
    line.feed('\n',[](char* p){assert(!p);});
}
