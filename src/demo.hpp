#pragma once
#include "editor.hpp"
#include <map>
namespace bf {
struct Demo : Link {
    std::map<int,Bytes> items;
    vector<Bytes> rates,pids;
    int stores=0,cal=0;
    string config="gyro_lpf1_static_hz = 250\r\nAllowed range: 0 - 1000\r\n\r\n"
        "blackbox_device = SDCARD\r\nAllowed values: NONE, SPIFLASH, SDCARD\r\n\r\n"
        "failsafe_delay = 15\r\nAllowed range: 0 - 200\r\n\r\n"
        "osd_rssi_alarm = 20\r\nAllowed range: 0 - 100\r\n\r\n"
        "vtx_channel = 4\r\nAllowed range: 0 - 8\r\n\r\n"
        "craft_name = Swift\r\nString length: 1 - 16\r\n";
    Demo() {
        items[Variant]={'B','T','F','L'}; items[Api]={0,1,48}; items[Version]={26,6,2};
        items[Status]={125,0,0,0,47,0,0,0,0,0,0,23,0,3,0,0,30,4,0,0,0,0,42,0};
        items[Ids]={0,1,2,27,35};
        string names="ARM;ANGLE;HORIZON;FAILSAFE;BEEPER;";
        items[Boxes]=Bytes(names.begin(),names.end());
        items[Modes]={0,0,28,48,1,1,16,32,2,1,32,48,35,3,28,48};
        rates.resize(6,{7,0,67,67,60,0,50,0,0,0,15,7,7,0,0,100,206,7,206,7,206,7,3,50});
        pids.resize(3,{45,80,30,48,84,34,45,80,0,50,50,75,40,0,0});
        items[Trim]={0,0,0,0}; items[Deadband]={3,4,0,50,0};
        items[Attitude]={14,0,250,255,42,0};
        items[Imu]={23,0,16,0,0,2,1,0,3,0,0,0,42,0,51,0,3,0};
        items[Analog]={163,120,0,210,3,32,0,93,6};
        items[Name]={'S','W','I','F','T'};
        items[BatteryState]={4,76,4,163,120,0,32,0,0,93,6};
        items[Altitude]={232,4,0,0,15,0};
        items[HomeGps]={42,0,75,0,1};
        items[Gps]={1,14,0,0,0,0,0,0,0,0,20,0,0,0,0,0};
        items[Motors]=Bytes(8,0);
        items[Vtx]={3,5,4,1,0,180,22,1,0};
        items[Failsafe]={15,10,232,3,0,100,0,1};
        items[Filter]=Bytes(30,0); put16(items[Filter],20,250); put16(items[Filter],1,75);
        items[Flash]=Bytes(13,0); items[Flash][0]=3; items[Flash][8]=1; items[Flash][11]=32;
        for(int x:{1502,1499,1500,992,986,1500,2010,986,1950,1000,1000,1000}) {
            items[Rc].push_back(x); items[Rc].push_back(x>>8);
        }
        items[Canvas]={30,16};
        Bytes d(10+2*80,0);
        d[0]=49; d[1]=1; d[2]=1; d[7]=80;
        for(int i=0;i<80;i++) put16(d,10+2*i,place(0,12,8));
        auto set=[&](int i,int x,int y){put16(d,10+i*2,place(0x3800,x,y));};
        set(1,1,1); set(2,14,7); set(6,23,14); set(7,1,14);
        set(12,1,12); set(14,24,3); set(29,11,11); set(46,23,1);
        set(3,15,3); set(4,15,7); set(34,11,1); set(15,1,3);
        set(9,24,12); set(8,12,14);
        d.insert(d.end(),{0,0,0,0,0,0,0,0,0,3,1,2,24,12,0,0,0,0});
        items[Osd]=d;
    }
    Bytes call(int cmd,const Bytes& p={}) override {
        auto& s=items[Status];
        switch(cmd) {
            case Lock: s[19]=p.at(0); break;
            case Rates: return rates.at(s[14]);
            case Pid: return pids.at(s[10]);
            case SetRates: rates.at(s[14])=p; break;
            case SetPid: pids.at(s[10])=p; break;
            case SetTrim: items[Trim]=p; break;
            case SetDeadband: items[Deadband]=p; break;
            case SetOsd: put16(items[Osd],10+2*p.at(0),u16(p,1)); break;
            case Store: stores++; break;
            case AccCal: case MagCal: cal=cmd; break;
            case Profile: s[(p.at(0)&128)?14:10]=p.at(0)&127; break;
            default: if(items.count(cmd)) return items[cmd]; else throw Rejected("No demo data");
        }
        return {};
    }
    string console(string cmd,bool=false) override {
        if(cmd=="#") return "CLI";
        if(cmd=="get") return config;
        if(cmd.rfind("set ",0)==0) {
            auto pos=cmd.find(" = ");
            return cmd.substr(4,pos-4)+" set to "+cmd.substr(pos+3);
        }
        return {};
    }
};
} // namespace bf
