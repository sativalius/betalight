#pragma once
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>
#include <fcntl.h>
#include <poll.h>
#include <sys/file.h>
#include <termios.h>
#include <unistd.h>

// Build on newer glibc while retaining the Debian 13 ARM64 termios ABI.
#if defined(__aarch64__) && defined(__GLIBC__)
asm(".symver cfsetspeed,cfsetspeed@GLIBC_2.17");
#endif

namespace bf {
using std::string;
using std::vector;
using std::to_string;
using Bytes = vector<uint8_t>;
inline int64_t now() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}
struct Error : std::runtime_error { using runtime_error::runtime_error; };
struct Rejected : Error { using Error::Error; };
inline void check(bool valid, string why="Unknown MSP format") {
    if (!valid) throw Error(why);
}
inline uint16_t u16(const Bytes& d,int p) {
    check(p>=0 && p+1<int(d.size()));
    return d[p] | (d[p+1]<<8);
}
inline int16_t s16(const Bytes& d,int p) { return int16_t(u16(d,p)); }
inline uint32_t u32(const Bytes& d,int p) { return u16(d,p) | (uint32_t(u16(d,p+2))<<16); }
inline void put16(Bytes& d,int p,uint16_t x) {
    check(p>=0 && p+1<int(d.size()));
    d[p]=x; d[p+1]=x>>8;
}

enum Cmd {
    Api=1, Variant=2, Version=3, Name=10, Battery=32, Modes=34, Flash=70, Failsafe=75,
    Osd=84, SetOsd=85, Vtx=88, Filter=92, Lock=99, Imu=102, Motors=104, Rc=105, Gps=106,
    HomeGps=107, Attitude=108, Altitude=109, Analog=110, BatteryState=130, Rates=111, Pid=112, Boxes=116, Ids=119, Deadband=125,
    Status=150, Canvas=189, SetPid=202, SetRates=204, AccCal=205, MagCal=206,
    Profile=210, SetDeadband=218, SetTrim=239, Trim=240, Store=250
};
struct Link {
    virtual bool disconnected() const {return false;}
    virtual ~Link()=default;
    virtual Bytes call(int cmd,const Bytes& payload={})=0;
    virtual string console(string cmd, bool finish=false)=0;
};

inline Bytes frame(int cmd,const Bytes& data) {
    check(data.size()<255 && cmd>0 && cmd<255);
    Bytes b={'$','M','<',uint8_t(data.size()),uint8_t(cmd)};
    b.insert(b.end(),data.begin(),data.end());
    uint8_t sum=0;
    for(size_t i=3;i<b.size();++i) sum^=b[i];
    b.push_back(sum);
    return b;
}

class Serial : public Link {
    int fd=-1;
    int64_t until=0;
    void ready(short flags) {
        pollfd p={fd,flags,0};
        int ms=int(until-now());
        check(ms>0 && poll(&p,1,ms)==1 && (p.revents&flags),"No response. Check USB");
    }
    void sendAll(const uint8_t* src,size_t n) {
        while(n) {
            ready(POLLOUT);
            auto count=write(fd,src,n);
            check(count>0,"USB write failed");
            src+=count; n-=count;
        }
    }
    uint8_t next() {
        ready(POLLIN);
        uint8_t b;
        check(read(fd,&b,1)==1,"USB disconnected");
        return b;
    }
public:
    explicit Serial(const string& path) {
        fd=open(path.c_str(),O_RDWR|O_NOCTTY|O_NONBLOCK|O_CLOEXEC);
        check(fd>=0,"Cannot open USB port");
        termios t{};
        if(flock(fd,LOCK_EX|LOCK_NB) || tcgetattr(fd,&t)) {
            close(fd); throw Error("USB port busy");
        }
        cfmakeraw(&t);
        cfsetspeed(&t,B115200);
        t.c_cflag=(t.c_cflag|CLOCAL|CREAD)&~CRTSCTS;
        if(tcsetattr(fd,TCSANOW,&t)) {close(fd); throw Error("USB setup failed");}
        tcflush(fd,TCIOFLUSH);
    }
    bool disconnected() const override {
        pollfd p{fd,0,0};
        return poll(&p,1,0)>0 && (p.revents&(POLLHUP|POLLERR|POLLNVAL));
    }
    ~Serial() override { close(fd); }
    Bytes call(int cmd,const Bytes& data={}) override {
        auto b=frame(cmd,data);
        until=now()+(cmd==Store?3500:900);
        sendAll(b.data(),b.size());
        for(;;) {
            if(next()!='$' || next()!='M') continue;
            int dir=next();
            if(dir!='>' && dir!='!') continue;
            int n=next(),id=next();
            uint8_t sum=n^id;
            auto checked=[&](){auto x=next(); sum^=x; return x;};
            if(n==255) { n=checked(); n+=int(checked())<<8; }
            check(n<=4096);
            Bytes reply(n);
            for(auto& x:reply) x=checked();
            check(next()==sum,"MSP checksum error");
            if(id!=cmd) continue;
            if(dir=='!') throw Rejected("FC rejected MSP "+to_string(cmd));
            return reply;
        }
    }
    string console(string cmd,bool finish=false) override {
        if(cmd!="#") cmd+='\r';
        until=now()+12000;
        sendAll(reinterpret_cast<const uint8_t*>(cmd.data()),cmd.size());
        if(finish) { usleep(100000); return {}; }
        string out;
        while(out.size()<512*1024) {
            char buf[2048];
            ready(POLLIN);
            auto n=read(fd,buf,sizeof buf);
            check(n>0,"CLI disconnected");
            out.append(buf,n);
            if(out.size()>=3 && out.compare(out.size()-3,3,"\n# ")==0)
                return out.substr(0,out.size()-3);
        }
        throw Error("CLI response too large");
    }
};

struct State {
    int pid,rate,nPid,sensors,load;
    uint32_t blocks;
    bool armed;
};
inline State decodeStatus(const Bytes& d) {
    check(d.size()>=22 && d[13]>0 && d[10]<d[13] && d[14]<6 && d[15]<=15);
    int flags=17+d[15];
    check(int(d.size())>=flags+5 && d[flags-1]>=17);
    return {d[10],d[14],d[13],u16(d,4),u16(d,11),u32(d,flags),bool(d[6]&1)};
}
struct Controller {
    Link& io;
    int api=0;
    string version;
    bool locked=false,cli=false,uncertain=false;
    explicit Controller(Link& l):io(l) {}
    State status() {return decodeStatus(io.call(Status));}
    State connect() {
        check(io.call(Variant)==Bytes({'B','T','F','L'}),"Betaflight required");
        auto a=io.call(Api);
        check(a.size()==3 && a[0]==0 && a[1]==1 && a[2]>=46 && a[2]<=49,"Requires MSP 1.46 - 1.49");
        api=a[2];
        auto v=io.call(Version);
        check(v.size()>=3);
        version=to_string(v[0]+(v[0]>=25?2000:0))+"."+to_string(v[1])+"."+to_string(v[2]);
        auto ids=io.call(Ids);
        check(!ids.empty() && ids.front()==0,"Unknown ARM status");
        auto s=status();
        check(!s.armed,"ARMED! Disarm first");
        return s;
    }
    State guard() {
        check(api>=46 && api<=49 && !cli && !uncertain,"Reconnect");
        auto s=status();
        check(!s.armed,"ARMED! Write blocked");
        constexpr int mask=1<<16;
        if(!locked) {
            check(!(s.blocks&mask),"MSP session already active");
            io.call(Lock,{1,0});
            locked=true;
            s=status();
        }
        check(!s.armed && (s.blocks&mask),"Arming block failed");
        return s;
    }
    void release() {
        if(cli) { io.console("exit",true); cli=false; locked=false; }
        if(locked && !uncertain) { io.call(Lock,{0,0}); locked=false; }
    }
    void calibrate(bool mag) {
        auto s=guard();
        check(s.sensors&(mag?4:1),"Missing sensor");
        io.call(mag?MagCal:AccCal);
    }
};
} // namespace bf
