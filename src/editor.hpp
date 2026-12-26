#pragma once
#include "protocol.hpp"
namespace bf {
inline string decimal(double n,int digits=2) {
    char tmp[64]; snprintf(tmp,sizeof tmp,"%.*f",digits,n); return tmp;
}
inline const char* axes[]={"Roll","Pitch","Yaw"};
inline const char* rateNames[]={"Betaflight","RaceFlight","KISS","Actual","Quick"};
inline const char* elements[]={
    "RSSI","Battery voltage","Crosshair","Horizon","Sidebars","Timer 1","Timer 2","Flight mode",
    "Craft name","Throttle","VTX channel","Current","mAh used","GPS speed","Satellites","Altitude",
    "Roll PID","Pitch PID","Yaw PID","Power","PID / rates","Warnings","Cell voltage","Longitude",
    "Latitude","Debug","Pitch angle","Roll angle","Battery bar","Disarmed","Home direction","Home distance",
    "Heading","Vertical speed","Compass","ESC-temp.","ESC RPM","Time left","Date and time","Adjustment",
    "CPU-temp.","Anti-gravity","G-force","Motor state","Log status","Flip arrow","Link quality","Flight distance",
    "Left stick","Right stick","Pilot","RPM frequency","Rate profile","PID profile","OSD profile","RSSI dBm",
    "RC channels","Camera frame","Efficiency","Flights","Up / down","TX power","Watt hours","AUX",
    "Ready","SNR","Goggle battery","VTX voltage","Bitrate","Delay","Distance","System LQ",
    "Goggle DVR","VTX DVR","System alerts","VTX-temp.","Fan speed","Lap time","Last lap","Best three",
    "Debug 2","Message 1","Message 2","Message 3","Message 4","Lidar","Serial text","Battery profile"
};
inline string label(int i) {
    return i>=0 && i<int(std::size(elements))?elements[i]:"Item "+to_string(i);
}
inline int col(int pos) { return (pos&31)|((pos>>5)&32); }
inline int row(int pos) { return (pos>>5)&31; }
inline int place(int pos,int x,int y) { return (pos&0xf800)|(x&31)|((x&32)<<5)|(y<<5); }
struct Grid {
    int w=0,h=0,profiles=1,selected=1,count=0,frameW=0,frameH=0,stickMode=0;
    void read(const Bytes& d,const Bytes& size) {
        check(d.size()>=10 && (d[0]&1) && d[7] && d[7]<254,"OSD unavailable");
        count=d[7];
        int i=10+2*count;
        check(i<int(d.size()));
        i+=1+d[i]; // statistics
        check(i<int(d.size()));
        i+=1+2*d[i]+7; // timers and warning masks
        check(i+1<int(d.size()));
        profiles=d[i]; selected=d[i+1];
        stickMode=i+2<int(d.size())?d[i+2]:0;
        frameW=i+4<int(d.size())?d[i+3]:0;
        frameH=i+4<int(d.size())?d[i+4]:0;
        check(profiles>=1 && profiles<=3 && selected>=1 && selected<=profiles);
        check(size.size()==2 && size[0] && size[0]<=64 && size[1] && size[1]<=32,"Unknown canvas size");
        w=size[0]; h=size[1];
    }
    int flag() const { return 1<<(10+selected); }
};

struct Field {
    string name;
    int offset,low,high,width=1;
    string unit="";
    int scale=1;
    int get(const Bytes& d) const {
        if(width==2) return u16(d,offset);
        if(width==-2) return s16(d,offset);
        return d.at(offset);
    }
    void step(Bytes& d,int n) const {
        int x=std::clamp(get(d)+n,low,high);
        if(width==1) d.at(offset)=x;
        else put16(d,offset,x);
    }
    string show(const Bytes& d) const {
        int x=get(d);
        if(unit=="mode") return x==0?"Off":x==1?"Scale":"Clip";
        if(scale<0) return decimal(double(x)/-scale,scale==-10?1:2)+unit;
        return to_string(x*scale)+unit;
    }
};
struct Editor {
    int cmd=0,setCmd=0;
    State initial{};
    Bytes base,data,canvas;
    Grid grid;
    vector<Field> fields;
    int pos(int i) const {return u16(data,10+i*2);}
    void move(int i,int dx,int dy) {
        auto p=pos(i);
        put16(data,10+i*2,place(p,std::clamp(col(p)+dx,0,grid.w-1),std::clamp(row(p)+dy,0,grid.h-1)));
    }
    void toggle(int i) {
        put16(data,10+i*2,pos(i)^grid.flag());
        if(pos(i)&grid.flag()) move(i,0,0);
    }
    void open(Controller& fc,int what) {
        cmd=what;
        initial=fc.status();
        fields.clear();
        if(cmd==Profile) {
            data={uint8_t(initial.rate),uint8_t(initial.pid)};
            fields={{"Rate profile",0,0,5},{"PID profile",1,0,initial.nPid-1}};
        } else data=fc.io.call(cmd);
        base=data;
        if(cmd==Rates) {
            check(data.size()==size_t(fc.api>=47?24:23) && data[22]<5 && data[14]<3);
            int type=data[22];
            int rc[]={0,12,11},expo[]={1,13,10};
            int maxRc[]={255,200,255,200,255},maxSuper[]={100,255,99,200,200};
            for(int i=0;i<3;i++) {
                string a=string(axes[i])+"  ";
                fields.push_back({a+(type==3?"Center":"RC rate"),rc[i],1,maxRc[type],1,
                    type==3?" d/s":"",type==3||type==1?10:-100});
                fields.push_back({a+(type>=3?"Max":type==1?"Acro+":"Super"),2+i,0,maxSuper[type],1,
                    type>=3?" d/s":type==1?"%":"",type>=3?10:type==1?1:-100});
                fields.push_back({a+"Expo",expo[i],0,100,1,"%"});
                fields.push_back({a+"Limit",16+2*i,200,1998,2," d/s"});
            }
            fields.push_back({"Throttle mid",6,0,100,1,"%"});
            fields.push_back({"Throttle expo",7,0,100,1,"%"});
            if(fc.api>=47) fields.push_back({"Throttle hover",23,0,100,1,"%"});
            fields.push_back({"Throttle limit",14,0,2,1,"mode"});
            fields.push_back({"Throttle maximum",15,25,100,1,"%"});
            setCmd=SetRates;
        } else if(cmd==Pid) {
            check(data.size()==15);
            for(int i=0;i<9;i++) fields.push_back({string(axes[i/3])+"   "+"PID"[i%3],i,0,250});
            setCmd=SetPid;
        } else if(cmd==Deadband) {
            check(data.size()==5);
            fields={{"Roll and pitch",0,0,32},{"Yaw",1,0,100}};
            setCmd=SetDeadband;
        } else if(cmd==Trim) {
            check(data.size()==4 && (initial.sensors&1),"No accelerometer");
            fields={{"Pitch",0,-300,300,-2," deg",-10},{"Roll",2,-300,300,-2," deg",-10}};
            setCmd=SetTrim;
        } else if(cmd==Osd) {
            canvas=fc.io.call(Canvas);
            grid.read(data,canvas);
        } else check(cmd==Profile);
    }
    string value(int i,const Bytes& d) const {
        return cmd==Profile?to_string(1+d.at(i)):fields.at(i).show(d);
    }
    vector<string> changes() const {
        vector<string> out;
        if(cmd==Osd) {
            for(int i=0;i<grid.count;i++) {
                int a=u16(base,10+2*i), b=pos(i);
                if(a==b) continue;
                string msg=label(i);
                if((a^b)&2047) msg+="  "+to_string(col(a))+","+to_string(row(a))+" > "+to_string(col(b))+","+to_string(row(b));
                for(int p=1;p<=grid.profiles;p++) {
                    int bit=1<<(10+p);
                    if((a^b)&bit) msg+="  P"+to_string(p)+(b&bit?"+":"-");
                }
                out.push_back(msg);
            }
        } else for(int i=0;i<int(fields.size());i++)
            if(fields[i].get(data)!=fields[i].get(base))
                out.push_back(fields[i].name+"   "+value(i,base)+" > "+value(i,data));
        return out;
    }
    double speed(int axis,double x) const {
        double rc=fields[4*axis].get(data),super=data[2+axis],expo=fields[4*axis+2].get(data)*.01;
        double cap=u16(data,16+2*axis),curve=x*(1-expo+expo*x*x);
        double factor=std::max(.01,1-x*super*.01);
        switch(data[22]) {
            case 0: return std::min(cap,2*(rc+14.54*std::max(rc-200,0.))*x*(1-expo+expo*x*x*x)/factor);
            case 1: return std::min(cap,10*rc*curve*(1+x*super*.01));
            case 2: return std::min(cap,2*rc*curve/factor);
            case 3: return std::min(cap,10*(x*rc+std::max(0.,super-rc)*x*x*(1-expo+expo*pow(x,4))));
            default: return std::min(cap,2*rc*x/std::max(.01,1-curve*(1-2*rc/std::max({2*rc,10*super,1.}))));
        }
    }
    void save(Controller& fc) {
        check(data!=base,"No changes");
        const auto s=fc.guard();
        check(s.rate==initial.rate && s.pid==initial.pid && s.nPid==initial.nPid,"Profile changed. Reopen");
        if(cmd!=Profile) check(fc.io.call(cmd)==base,"FC changed. Reopen");
        if(cmd==Osd) check(fc.io.call(Canvas)==canvas,"Canvas changed. Reopen");
        auto verify=[&] {
            auto t=fc.status();
            check(!t.armed && (t.blocks&(1<<16)),"Check arming status");
            if(cmd==Profile) check(t.rate==data[0] && t.pid==data[1],"Profile not confirmed");
            else {
                check(t.rate==s.rate && t.pid==s.pid,"Profile changed");
                check(fc.io.call(cmd)==data,"Readback failed");
            }
        };
        // A timeout after SET can leave unsaved changes in FC RAM. Never auto-retry.
        fc.uncertain=true;
        if(cmd==Osd) {
            for(int i=0;i<grid.count;i++) if(pos(i)!=u16(base,10+2*i))
                fc.io.call(SetOsd,{uint8_t(i),uint8_t(pos(i)),uint8_t(pos(i)>>8),1});
        } else if(cmd==Profile) {
            if(data[1]!=base[1]) fc.io.call(Profile,{data[1]});
            if(data[0]!=base[0]) fc.io.call(Profile,{uint8_t(128|data[0])});
        } else fc.io.call(setCmd,data);
        verify();
        fc.io.call(Store);
        verify();
        fc.uncertain=false;
        base=data;
    }
};
} // namespace bf
