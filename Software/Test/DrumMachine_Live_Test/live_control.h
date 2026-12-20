#pragma once
#include "test_config.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>

namespace live {
constexpr std::array<const char*, 24> names{
    "dac1","dac2","dac3","dac4","dac5",
    "hihat_volume","snare_volume","fm_volume",
    "hihat_tone","hihat_decay","hihat_open","hihat_pitch",
    "snare_attack","snare_snappy","snare_drum_vca","snare_decay","snare_pitch",
    "fm_mod_pitch","fm_pb_level","fm_pb_decay","fm_pitch","fm_decay","fm_shape","free_vca"
};
constexpr const char* drum_name(test::Drum d) {
    return d == test::Drum::FM ? "fm" : d == test::Drum::Snare ? "snare" : "hihat";
}
constexpr bool is_volume(unsigned n) { return n >= 6 && n <= 8; }
constexpr float max_voltage(unsigned n) { return is_volume(n) || n == 24 ? 3.3f : 5.0f; }

inline bool parse_drum(const char* s, test::Drum& d) {
    for (auto v : test::sequence) if (!std::strcmp(s, drum_name(v))) { d = v; return true; }
    return false;
}
inline unsigned channel(const char* s) {
    for (unsigned i=0;i<names.size();++i) if (!std::strcmp(s,names[i])) return i+1;
    if (std::strncmp(s,"dac",3)!=0) return 0;
    for (unsigned n=1;n<=24;++n) { char b[8]; std::snprintf(b,sizeof b,"dac%u",n); if (!std::strcmp(s,b)) return n; }
    return 0;
}
inline bool number(const char* s, float& f) {
    // Decimal point only. Reject NaN, infinity, extra text and non-decimal syntax.
    bool digit=false, dot=false;
    for (auto p=s; *p; ++p) {
        if (*p>='0' && *p<='9') digit=true;
        else if (*p=='.' && !dot) dot=true;
        else return false;
    }
    if (!digit) return false;
    char* end=nullptr; f=std::strtof(s,&end);
    return end && *end=='\0' && std::isfinite(f);
}
inline bool milliseconds(const char* s,unsigned lo,unsigned hi,unsigned& v) {
    unsigned x=0;
    if (!*s) return false;
    for (;*s;++s) { if (*s<'0'||*s>'9') return false; unsigned t=*s-'0'; if (x>(hi-t)/10) return false; x=x*10+t; }
    if(x<lo||x>hi) return false;
    v=x;return true;
}

// Interface H: write_dac(logical channel, volts), switch_pin(gpio, state),
// pulse(drum, ms), reply(string). Pulse is synchronous and short.
template<class H> class Control {
    H& hw;
    std::array<float,24> values=test::initial_voltages;
    test::Drum selected=test::selected_drum;
    bool running=true, cycling=test::cycle_all_drums;
    bool fm_state=test::fm_switch, mode_state=test::mode_switch;
    unsigned period=test::interval_ms, width=test::trigger_ms, hits=0;
    uint64_t next=0;
    void out(const char* s) { hw.reply(s); }
    void apply(unsigned n) {
        const float v=is_volume(n) && n!=test::volume_dac(selected) ? test::mute_voltage : values[n-1];
        hw.write_dac(n,v);
    }
    void select(test::Drum d) {
        if (d==selected) return;
        for (auto v:test::sequence) hw.write_dac(test::volume_dac(v),test::mute_voltage);
        selected=d; apply(test::volume_dac(d));
    }
    void value(unsigned n) {
        char b[120];
        float actual=is_volume(n) && n!=test::volume_dac(selected) ? test::mute_voltage : values[n-1];
        std::snprintf(b,sizeof b,"VALUE %s %.4f %.4f dac%u",names[n-1],double(values[n-1]),double(actual),n);
        out(b);
    }
    void status() {
        char b[160];
        std::snprintf(b,sizeof b,"STATUS %s %s %u %u %u %u",drum_name(selected),running?(cycling?"all":"auto"):"stop",period,width,unsigned(fm_state),unsigned(mode_state));
        out(b);
    }
    void reset_values(uint64_t now) {
        values=test::initial_voltages;
        for (auto d:test::sequence) { values[test::volume_dac(d)-1]=test::volume(d); hw.write_dac(test::volume_dac(d),test::mute_voltage); }
        apply(24);
        for(unsigned n=1;n<=24;++n) if(!is_volume(n)&&n!=24) apply(n);
        apply(test::volume_dac(selected));
        fm_state=test::fm_switch;mode_state=test::mode_switch;
        hw.switch_pin(test::gpio_fm_switch,fm_state); hw.switch_pin(test::gpio_mode_switch,mode_state);
        next=now+period;
    }
    void strike(test::Drum d) {
        // Allow DAC/VCA to settle after a change of voice.
        select(d); hw.pulse(d,width);
    }
public:
    explicit Control(H& hardware):hw(hardware) {}
    void init(uint64_t now) { reset_values(now); }
    void tick(uint64_t now) {
        if(!running||now<next) return;
        if(cycling) {
            auto d=test::sequence[(hits/test::hits_per_drum)%3];
            strike(d); hits=(hits+1)%(test::hits_per_drum*3);
        } else strike(selected);
        // No catch-up bursts after long USB/terminal output.
        next=now+period;
    }
    void command(char* line,uint64_t now) {
        char* a[5]{}; unsigned n=0;
        char* p=line;
        while (*p) {
            while (*p==' '||*p=='\t') ++p;
            if (!*p) break;
            if(n==5) {out("ERR too many arguments");return;}
            a[n++]=p; while(*p&&*p!=' '&&*p!='\t') ++p;
            if(*p) *p++='\0';
        }
        if(!n)return;
        const char* cmd=a[0]; test::Drum d; unsigned v; float f;
        if(!std::strcmp(cmd,"help")&&n==1) {
            out("Commands: list | status | get NAME | set NAME VOLTS | select DRUM | hit [DRUM]");
            out("auto [fm|snare|hihat|all] | stop | interval MS | pulse MS | fm 0|1 | mode 0|1 | defaults");
            out("NAME: parameter or dac1..dac24 (Drum mapping); decimal point; VALUE name requested applied dacN");
        } else if(!std::strcmp(cmd,"list")&&n==1) {
            status();
            for(unsigned i=1;i<=24;++i)value(i);
        } else if(!std::strcmp(cmd,"status")&&n==1) status();
        else if(!std::strcmp(cmd,"get")&&n==2&&channel(a[1])) value(channel(a[1]));
        else if(!std::strcmp(cmd,"set")&&n==3&&channel(a[1])&&number(a[2],f)&&f<=max_voltage(channel(a[1]))) {
            unsigned k=channel(a[1]); values[k-1]=f; apply(k); value(k);
        } else if(!std::strcmp(cmd,"select")&&n==2&&parse_drum(a[1],d)) {
            select(d); running=false; cycling=false; status();
        } else if(!std::strcmp(cmd,"hit")&&(n==1||(n==2&&parse_drum(a[1],d)))) {
            strike(n==1?selected:d); next=now+period; status();
        } else if(!std::strcmp(cmd,"auto")&&(n==1||(n==2&&(!std::strcmp(a[1],"all")||parse_drum(a[1],d))))) {
            cycling=n==2&&!std::strcmp(a[1],"all");
            if(n==2&&!cycling)select(d);
            if(cycling)select(test::sequence[0]);
            hits=0; running=true;next=now+period;status();
        } else if(!std::strcmp(cmd,"stop")&&n==1) {running=false;cycling=false;status();}
        else if(!std::strcmp(cmd,"interval")&&n==2&&milliseconds(a[1],250,60000,v)) {period=v;next=now+period;status();}
        else if(!std::strcmp(cmd,"pulse")&&n==2&&milliseconds(a[1],1,100,v)) {width=v;status();}
        else if((!std::strcmp(cmd,"fm")||!std::strcmp(cmd,"mode"))&&n==2&&(!std::strcmp(a[1],"0")||!std::strcmp(a[1],"1"))) {
            bool b=*a[1]=='1';
            if(!std::strcmp(cmd,"fm")){fm_state=b;hw.switch_pin(test::gpio_fm_switch,b);}
            else {mode_state=b;hw.switch_pin(test::gpio_mode_switch,b);}
            status();
        } else if(!std::strcmp(cmd,"defaults")&&n==1) {reset_values(now);out("OK defaults");status();}
        else out("ERR invalid command/value; help");
        out("END");
    }
};

// One independent line buffer per transport; CR, LF and CRLF supported.
struct Line {
    char text[128]{};
    unsigned used=0; bool overflow=false;
    template<class F> void feed(int c,F process) {
        if(c=='\r'||c=='\n') {
            if(used||overflow){text[used]='\0';process(overflow?nullptr:text);}
            used=0;overflow=false;return;
        }
        if(c==8||c==127) {if(used&&!overflow)--used;return;}
        if(c=='\t'||(c>=32&&c<=126)) {
            if(used<sizeof(text)-1&&!overflow)text[used++]=char(c);
            else overflow=true;
        } else overflow=true;
    }
};
}
