#pragma once
#include "editor.hpp"
#include <map>
#include <sstream>
namespace bf {
using Rows=vector<std::pair<string,string>>;
inline vector<string> liveNames={"Receiver","Attitude and heading","Battery and current","Status and arming","Sensors","GPS",
    "Modes and AUX","Motor outputs","Filters","Failsafe","Video transmitter","Blackbox flash"};
inline Rows telemetry(Controller& fc,int page) {
    const int commands[]={Rc,Attitude,Analog,Status,Imu,Gps,Modes,Motors,Filter,Failsafe,Vtx,Flash};
    auto d=fc.io.call(commands[page]);
    Rows out;
    auto add=[&](string key,int x,string unit=""){out.emplace_back(key,to_string(x)+unit);};
    if(page==0||page==7) {
        check(d.size()>=2 && d.size()%2==0);
        for(int i=0;i<int(d.size()/2);i++)
            add(page==7?"Motor "+to_string(i+1):i<3?axes[i]:i==3?"Throttle":"AUX "+to_string(i-3),u16(d,2*i));
    } else if(page==1) {
        for(int i=0;i<2;i++) out.emplace_back(axes[i],decimal(s16(d,2*i)*.1,1)+" deg");
        add("Heading",s16(d,4)," deg");
    } else if(page==2) {
        out={{"Voltage",decimal(u16(d,7)*.01)+" V"},{"Current",decimal(s16(d,5)*.01)+" A"}};
        add("Used",u16(d,1)," mAh");add("RSSI (0 - 1023)",u16(d,3));
    } else if(page==3) {
        State t=decodeStatus(d);
        out={{"Motor state",t.armed?"ARMED":"Disarmed"},{"MSP","1."+to_string(fc.api)}};
        add("CPU",t.load,"%"); add("PID cycle",u16(d,0)," us");add("I2C errors",u16(d,2));
        const char* blockers[]={"Gyro","Failsafe","RX loss","Not disarmed","Box failsafe","Runaway","Crash",
            "Throttle","Angle","Boot delay","Prearm","CPU","Calibrating","CLI","CMS","BST","MSP","Paralyze",
            "GPS","Rescue","DShot","Reboot required","DShot bitbang","ACC calibration","Motor protocol"};
        for(unsigned i=0;i<32;i++) if(t.blocks&(1u<<i))
            out.emplace_back(i<std::size(blockers)?blockers[i]:"Flag "+to_string(i),"Blocked");
    } else if(page==4) {
        for(int i=0;i<9;i++) add(string(i<3?"ACC ":i<6?"Gyro ":"Mag ")+"XYZ"[i%3],s16(d,2*i));
    } else if(page==5) {
        check(d.size()>=16);
        out.emplace_back("Fix",d[0]?"Yes":"No");add("Satellites",d[1]);
        out.emplace_back("Latitude",decimal(int32_t(u32(d,2))*1e-7,6));
        out.emplace_back("Longitude",decimal(int32_t(u32(d,6))*1e-7,6));
        add("Altitude",u16(d,10)," m");out.emplace_back("Speed",decimal(u16(d,12)*.036,1)+" km/h");
    } else if(page==6) {
        check(d.size()%4==0);
        auto ids=fc.io.call(Ids),names=fc.io.call(Boxes);
        std::istringstream input(string(names.begin(),names.end()));
        std::map<int,string> boxes;
        for(auto id:ids) std::getline(input,boxes[id],';');
        for(size_t i=0;i<d.size();i+=4) if(d[i+2]<d[i+3]) {
            string key=boxes[d[i]];
            if(key.empty()) key="ID "+to_string(d[i]);
            out.emplace_back(key+"  AUX "+to_string(d[i+1]+1),to_string(900+d[i+2]*25)+" - "+to_string(900+d[i+3]*25));
        }
    } else if(page==8) {
        add("Gyro LPF 1 static",u16(d,20)," Hz");add("Gyro LPF 2",u16(d,22)," Hz");
        add("D-term LPF 1 static",u16(d,1)," Hz");add("D-term LPF 2",u16(d,26)," Hz");
        add("Yaw LPF",u16(d,3)," Hz");add("Gyro notch 1",u16(d,5)," Hz");add("Gyro notch 2",u16(d,13)," Hz");
    } else if(page==9) {
        check(d.size()>=8);
        out.emplace_back("Procedure",d[7]==0?"Land":d[7]==1?"Drop":d[7]==2?"GPS rescue":"Unknown");
        add("Delay",d[0]*100," ms");add("Landing time",d[1]*100," ms");add("Throttle",u16(d,2));
    } else if(page==10) {
        check(d.size()>=8);
        add("Band",d[1]);add("Channel",d[2]);add("Power level",d[3]);
        add("Frequency",u16(d,5)," MHz");out.emplace_back("Pit mode",d[4]?"On":"Off");
    } else {
        check(d.size()>=13 && (d[0]&2),"No dataflash");
        add("Capacity",u32(d,5)/1024," KiB");add("Used",u32(d,9)/1024," KiB");
    }
    if(out.empty()) out.emplace_back("No data","");
    return out;
}
} // namespace bf
