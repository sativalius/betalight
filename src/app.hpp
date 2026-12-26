#pragma once
#include "advanced.hpp"
#include "camera.hpp"
#include "quad.hpp"
#include "osd.hpp"
#include "demo.hpp"
#include "display.hpp"
#include "telemetry.hpp"
#include <glob.h>
#include <memory>

namespace ui {
using namespace screen;
enum Page { Start,Home,More,Calibration,Timer,Live,Monitor,Edit,Layout,Advanced,Review,Help };
enum Modal { None,Notice,Discard,StartCal,StartExpert,Export,LeaveCli,Disconnect };
inline vector<string> tiles={"Rates","OSD editor","Calibrate","PID tuning","Live data","More"};
inline vector<string> more={"Profiles","Deadband","ACC trim","Expert settings","Create backup","Controls","Disconnect"};
inline vector<string> calibration={"Accelerometer","Compass","ACC trim"};
inline int wrap(int x,int n){return n?(x%n+n)%n:0;}
struct App {
    Camera camera;
    string usbHint;
    Quad quad;
    Overlay overlay;
    ui::Canvas preview;
    bool fullscreen=false;
    int64_t nextStatus=0;
    Page page=Start,parent=Home,previous=Home;
    Modal modal=None;
    std::unique_ptr<Link> io;
    std::unique_ptr<Controller> fc;
    bool demo=false,moving=false,search=false;
    int tile=0,sub=0,sel=0,idx=0,review=0,osdOld=0,port=0,livePage=0;
    int64_t nextUpdate=0,deadline=0;
    State status{};
    Editor ed;
    Rows rows;
    vector<string> ports,diff,values;
    vector<Option> options;
    vector<int> matches;
    string query,title;
    string mode() const { return demo?"DEMO":fc && fc->locked?"USB  MSP":"USB"; }
    void notice(string h,string a,string b="",string c="",unsigned color=amber) {
        modal=Notice;message(h,a,b,c,"OK   Close",color);
    }
    void scan() {
        string previousPort=ports.empty()?"":ports.at(port);
        ports.clear();
        for(auto pattern:{"/dev/ttyACM*","/dev/ttyUSB*"}) {
            glob_t files{};
            if(glob(pattern,0,nullptr,&files)==0)
                for(size_t i=0;i<files.gl_pathc;i++) ports.emplace_back(files.gl_pathv[i]);
            globfree(&files);
        }
        auto it=std::find(ports.begin(),ports.end(),previousPort);
        port=it==ports.end()?0:int(it-ports.begin());
    }
    void close() {
        camera.stop();
        usbHint.clear();search=moving=false;
        if(fc) fc->release();
        fc.reset();io.reset(); demo=false; page=Start; modal=None; tile=0;port=0;scan();
    }
    void failure(string why) {
        camera.stop();
        bool uncertain=fc && (fc->uncertain || fc->cli || fc->locked);
        if(fc && fc->cli) {try{fc->release();}catch(...){}}
        fc.reset();io.reset();demo=false;page=Start;scan();
        search=moving=false;query.clear();matches.clear();diff.clear();ed=Editor{};
        modal=None;nextUpdate=0;
        if(!uncertain) {usbHint=why;return;}
        notice("Connection stopped",why,"Power cycle the FC before use.",
                "Check settings and arming status.",red);
    }
    void connect(bool fake) {
        demo=fake;
        if(fake) io=std::make_unique<Demo>();
        else {
            scan();
            if(ports.empty()) {usbHint="Waiting for USB data on USB-A or C1";return;}
            message("Connecting",ports[port],"Checking Betaflight...","","",accent);
            io=std::make_unique<Serial>(ports[port]);
        }
        fc=std::make_unique<Controller>(*io);
        status=fc->connect();usbHint.clear();
        page=Home; tile=0;nextUpdate=0;
    }
    void editor(int cmd,string name) {
        ed.open(*fc,cmd);
        parent=page;page=cmd==Osd?Layout:Edit;
        moving=false;sel=0;title=name;query.clear();search=false;
        if(cmd==Rates) title+="  /  "+string(rateNames[ed.data[22]])+"  R"+to_string(ed.initial.rate+1);
        if(cmd==Pid) title+="  /  P"+to_string(ed.initial.pid+1);
        if(cmd==Osd) {
            filter();fullscreen=false;nextUpdate=nextStatus=0;
            overlay.open(*io,demo);
        }
    }
    void filter() {
        matches.clear();
        int n=page==Layout?ed.grid.count:int(options.size());
        for(int i=0;i<n;i++) {
            string item=page==Layout?label(i):options[i].name;
            for(char& c:item) if(c>='A'&&c<='Z') c+='a'-'A';
            if(item.find(query)!=string::npos) matches.push_back(i);
        }
        if(page==Layout) {
            std::stable_partition(matches.begin(),matches.end(),[&](int i){return ed.pos(i)&ed.grid.flag();});
        }
        sel=0;
    }
    void expert() {
        message("Reading settings","Loading available options and limits.","Please wait...","","",accent);
        enterCli(*fc);
        options=parseOptions(io->console("get"));
        check(!options.empty(),"No CLI settings");
        values.clear();
        for(auto& o:options) values.push_back(o.value);
        page=Advanced;query.clear();search=false;filter();
    }
    void ask(Modal m) {
        modal=m;
        const string keys="ESC   Cancel        Y   Confirm";
        if(m==StartCal)
            message(sub?"Compass":"Accelerometer","Remove props and disarm the drone.",
                    sub?"Start rotating immediately.":"Place the drone on a level surface.",
                    sub?"Turn on all axes for 45 seconds.":"Keep it perfectly still.",keys);
        if(m==Discard) message("Discard changes?","Unsaved edits will be lost.","","",keys);
        if(m==LeaveCli) message("Leave expert mode?","Unsaved edits will be lost.","The flight controller will reboot.","",keys);
        if(m==StartExpert||m==Export)
            message(m==Export?"Create backup?":"Open expert settings?","Remove props before using CLI.",
                    "The FC will reboot on exit.",m==Export?"Stores diff all locally.":"Make a backup first.",keys);
        if(m==Disconnect) message("Disconnect?","Turn off the ARM switch first.","Releases the MSP arming block.","",keys);
    }
    void confirm() {
        auto m=modal;modal=None;
        if(m==StartCal) {
            fc->calibrate(sub==1);
            page=Timer;deadline=now()+(sub?45000:5000);nextUpdate=0;
        } else if(m==Discard) page=parent;
        else if(m==LeaveCli || m==Disconnect) close();
        else if(m==StartExpert) expert();
        else if(m==Export) {
            message("Create backup","Reading configuration...","","","",accent);
            enterCli(*fc);
            auto file=backup(*fc);
            close();
            auto split=file.rfind('/');
            notice("Backup saved",file.substr(0,split),file.substr(split+1),"Reconnect after reboot.",accent);
        }
    }
    void reviewEdits() {
        diff.clear();
        if(page==Advanced) {
            for(size_t i=0;i<options.size();i++) if(values[i]!=options[i].value)
                diff.push_back(options[i].name+"  "+options[i].value+" > "+values[i]);
        } else diff=ed.changes();
        if(diff.empty()){notice("No changes","Change a setting first.");return;}
        previous=page;page=Review;review=0;
    }
    void save() {
        message("Saving","Keep the USB cable connected.","","","",accent);
        if(previous==Advanced) {
            bool simulated=demo;
            applyOptions(*fc,options,values);
            close();
            notice(simulated?"Demo complete":"Save requested",simulated?"No FC was changed.":"Wait for the FC to reboot.",
                    simulated?"":"Reconnect and verify your settings.","",accent);
        } else {
            ed.save(*fc);status=fc->status();page=parent;
            notice(demo?"Demo saved":"Saved",demo?"Only stored in demo memory.":"FC values read back and verified.",
                    to_string(diff.size())+" setting(s) changed.","",accent);
        }
    }
    void homeKey(int dx,int dy,bool ok,int k) {
        if(k==KEY_ESC) {ask(Disconnect);return;}
        if(k>=KEY_1 && k<=KEY_6) {tile=k-KEY_1;ok=true;}
        tile=wrap(tile+dx+3*dy,6);
        if(!ok) return;
        sub=0;
        switch(tile) {
            case 0:editor(Rates,tiles[0]);break;
            case 1:editor(Osd,tiles[1]);break;
            case 2:
                page=Calibration;quad.zero=0;quad.valid=false;
                nextUpdate=0;nextStatus=0;break;
            case 3:editor(Pid,tiles[3]);break;
            case 4:page=Live;break;
            case 5:page=More;break;
        }
    }
    void menuKey(int step,bool ok) {
        auto& menu=page==More?more:page==Live?liveNames:calibration;
        sub=wrap(sub+step,menu.size());
        if(!ok) return;
        if(page==Live) {
            rows=telemetry(*fc,sub);livePage=sub;page=Monitor;sel=0;nextUpdate=now()+180;
        } else if(page==Calibration) {
            if(sub<2) {
                if(!(status.sensors&(sub?4:1))) notice("No sensor","Unavailable on this FC.");
                else ask(StartCal);
            } else editor(Trim,"ACC trim");
        } else switch(sub) {
            case 0:editor(Profile,more[0]);break;
            case 1:editor(Deadband,more[1]);break;
            case 2:editor(Trim,more[2]);break;
            case 3:ask(StartExpert);break;
            case 4:if(demo) notice("Demo mode","Connect a flight controller first.");else ask(Export);break;
            case 5:page=Help;break;
            case 6:ask(Disconnect);break;
        }
    }
    void key(int k) {
        bool esc=k==KEY_ESC,ok=k==KEY_ENTER||k==KEY_KPENTER||k==KEY_OK;
        if(modal!=None) {
            if(modal==Notice) {if(esc||ok) modal=None;return;}
            if(esc) modal=None;else if(k==KEY_Y) confirm();
            return;
        }
        if(search) {
            if(esc || ok) {search=false;if(esc){query.clear();filter();}return;}
            if(k==KEY_BACKSPACE && !query.empty()) query.pop_back();
            else if(char c=asciiKey(k); c && query.size()<32) query+=c;
            filter();return;
        }
        int dx=(k==KEY_RIGHT||k==KEY_D)-(k==KEY_LEFT||k==KEY_A);
        int dy=(k==KEY_DOWN||k==KEY_X||k==KEY_S)-(k==KEY_UP||k==KEY_F||k==KEY_W);
        int delta=dx+10*((k==KEY_E)-(k==KEY_Q));
        if(page==Start) {
            if(k==KEY_M) connect(true);
            else if(ok||k==KEY_R) connect(false);
            else port=wrap(port+dx+dy,ports.size());
        } else if(page==Home) homeKey(dx,dy,ok,k);
        else if((page==Timer || page==Calibration) && k==KEY_R) quad.zero=quad.yaw;
        else if(page==Timer) return;
        else if(page==Review) {
            if(esc) page=previous;
            else if(k==KEY_Y) save();
            else review=wrap(review+dy+dx,diff.size());
        } else if(page==Edit) {
            if(esc) {if(ed.data!=ed.base) ask(Discard);else page=parent;}
            else if(ok) reviewEdits();
            else {
                sel=wrap(sel+dy,ed.fields.size());
                auto& field=ed.fields[sel];
                if(delta) field.step(ed.data,delta);
                if(k==KEY_U) field.step(ed.data,field.get(ed.base)-field.get(ed.data));
            }
        } else if(page==Layout && (k==KEY_V || (fullscreen && esc))) {
            fullscreen=!fullscreen;
        } else if(page==Layout && k==KEY_C) {
            if(camera.active()) camera.stop();
            else if(!camera.openCamera()) notice("Camera unavailable",camera.error,"Press C to retry.");
        } else if(page==Layout && fullscreen) return;
        else if(page==Layout && moving) {
            if(esc) put16(ed.data,10+idx*2,osdOld);
            if(esc||ok) moving=false;
            else ed.move(idx,dx,dy);
        } else if(page==Layout||page==Advanced) {
            if(k==KEY_Z) search=true;
            else if(esc && !query.empty()) {query.clear();filter();}
            else if(esc) {
                if(page==Advanced) ask(LeaveCli);
                else if(ed.data!=ed.base) ask(Discard);else page=parent;
            } else if(k==KEY_B || (ok && page==Advanced)) reviewEdits();
            else if(!matches.empty()) {
                sel=wrap(sel+dy+(page==Layout?dx*5:0),matches.size());
                idx=matches[sel];
                if(page==Layout) {
                    if(ok) {
                        osdOld=ed.pos(idx);
                        if(!(osdOld&ed.grid.flag())) ed.toggle(idx);
                        moving=true;
                    } else if(k==KEY_SPACE) ed.toggle(idx);
                    else if(k==KEY_P) {ed.grid.selected=ed.grid.selected%ed.grid.profiles+1;filter();}
                    else if(k==KEY_U) put16(ed.data,10+2*idx,u16(ed.base,10+2*idx));
                } else {
                    if(delta) values[idx]=options[idx].step(values[idx],delta);
                    if(k==KEY_U) values[idx]=options[idx].value;
                }
            }
        } else if(page==Monitor) {
            if(esc) page=Live;
            else sel=wrap(sel+dy+dx,rows.size());
        } else if(page==Help) {if(esc||ok) page=More;}
        else if(esc) page=Home;
        else menuKey(dx+dy,ok);
    }
    bool update() {
        if(io && io->disconnected()) {failure("USB disconnected");return true;}
        if(camera.active()) {
            if(page!=Layout || modal!=None) camera.stop();
            else {
                bool fresh=camera.pollFrame();
                if(!camera.active()) {
                    notice("Camera unavailable",camera.error,"Grid restored. Press C to retry.");
                    return false;
                }
                if(fresh && now()<nextUpdate) return true;
            }
        }
        if(modal!=None || now()<nextUpdate || (fc && fc->cli)) return false;
        nextUpdate=now()+1200;
        if(page==Start) {
            nextUpdate=now()+400;
            auto old=ports;scan();
            if(old!=ports && !ports.empty()) usbHint.clear();
            return old!=ports;
        }
        if(page==Timer || page==Calibration) {
            if(now()>=nextStatus) {
                status=fc->status();
                check(!status.armed,"ARMED! Disarm first");
                nextStatus=now()+1000;
            }
            if(status.sensors&1) {
                try {
                    quad.read(io->call(Attitude));
                    if(demo && (page!=Timer || sub)) {
                        float t=now()%60000/1000.f;
                        quad.roll=24*sinf(t*1.6f);quad.pitch=14*cosf(t);
                        quad.yaw=fmodf(t*24,360);
                    }
                } catch(const Rejected&) {quad.valid=false;}
            } else quad.valid=false;
            if(page==Timer && now()>=deadline) {
                page=Calibration;
                status=fc->status();
                notice("Timer finished","Calibration command accepted.","Verify the orientation before flight.",
                       "The FC does not report success.",accent);
            }
            nextUpdate=now()+66;return true;
        }
        if(page==Layout) {
            if(now()>=nextStatus) {
                auto d=io->call(Status);
                status=decodeStatus(d);
                check(!status.armed,"ARMED! Disarm first");
                overlay.cache[Status]=d;nextStatus=now()+700;
            }
            overlay.refresh(*io);nextUpdate=now()+100;return true;
        }
        if(page==Monitor && livePage!=6 && livePage<8) {
            rows=telemetry(*fc,livePage);sel=wrap(sel,rows.size());nextUpdate=now()+160;return true;
        }
        if(fc) {
            auto last=status;status=fc->status();
            check(!status.armed,"ARMED! Disarm first");
            return last.rate!=status.rate || last.pid!=status.pid || last.sensors!=status.sensors;
        }
        return false;
    }
    void draw();
    void drawEditor();
    void drawOSD();
    void drawExpert();
};
} // namespace ui
