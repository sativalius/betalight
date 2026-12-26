#include "advanced.hpp"
#include "demo.hpp"
#include "telemetry.hpp"
#include "camera.hpp"
#include "quad.hpp"
#include "osd.hpp"
#include <cassert>
#include <thread>
#include <pty.h>
using namespace bf;
template <typename F> void fails(F f) {
    try {f();} catch (const Error&) {return;}
    assert(false);
}
static void serialPort() {
    int master,slave;
    char path[100];
    assert(openpty(&master,&slave,path,nullptr,nullptr)==0);
    Serial port(path);
    auto reply=[&](int id,int n,bool broken=false,bool reject=false) {
        uint8_t req[6];
        for(int i=0;i<6;i++) assert(read(master,req+i,1)==1);
        assert(req[0]=='$' && req[1]=='M' && req[2]=='<' && !req[3] && req[4]==id && req[5]==id);
        Bytes data={'$','M',uint8_t(reject?'!':'>'),uint8_t(std::min(n,255)),uint8_t(id)};
        if(n>=255) {data.push_back(n);data.push_back(n>>8);}
        for(int i=0;i<n;i++) data.push_back(i);
        uint8_t sum=broken;
        for(size_t i=3;i<data.size();i++) sum^=data[i];
        data.push_back(sum);
        assert(write(master,data.data(),4)==4);
        usleep(1000);
        assert(write(master,data.data()+4,data.size()-4)==ssize_t(data.size()-4));
    };
    std::thread server([&]{
        reply(1,3);reply(84,301);reply(3,3,true);reply(108,0,false,true);
        char c;
        assert(read(master,&c,1)==1 && c=='#');
        string cli="\r\nEntering CLI Mode\r\n# ";
        assert(write(master,cli.data(),cli.size())==ssize_t(cli.size()));
    });
    assert(port.call(Api)==Bytes({0,1,2}));
    auto big=port.call(Osd);assert(big.size()==301 && big.back()==44);
    fails([&]{port.call(Version);});fails([&]{port.call(Attitude);});
    assert(port.console("#").find("Entering CLI")!=string::npos);
    server.join();
    assert(!port.disconnected());close(master);assert(port.disconnected());close(slave);
}
struct Broken: Demo {
    bool corrupt=false,refuse=false;
    Bytes call(int cmd,const Bytes& p={}) override {
        if(cmd==SetRates && corrupt) return {};
        if(cmd==Store && refuse) throw Rejected("test");
        return Demo::call(cmd,p);
    }
};
static void transportEdits() {
    int master,slave;
    char path[128];
    assert(openpty(&master,&slave,path,nullptr,nullptr)==0);
    Serial port(path);
    Demo memory;
    std::thread server([&]{
        auto receive=[&] {
            uint8_t c=0;
            assert(read(master,&c,1)==1);
            return c;
        };
        while(true) {
            assert(receive()=='$' && receive()=='M' && receive()=='<');
            int n=receive(),id=receive();
            Bytes data(n);
            for(auto& c:data)c=receive();
            assert(receive()==frame(id,data).back());
            auto reply=frame(id,memory.call(id,data));reply[2]='>';
            assert(write(master,reply.data(),reply.size())==ssize_t(reply.size()));
            if(id==Lock && !data[0]) break;
        }
    });
    Controller fc(port);fc.connect();
    for(int cmd:{Rates,Pid,Osd}) {
        Editor ed;ed.open(fc,cmd);
        if(cmd==Osd) ed.move(1,1,1);
        else ed.fields[0].step(ed.data,1);
        ed.save(fc);
        Editor after;after.open(fc,cmd);assert(after.base==ed.data);
    }
    fc.release();server.join();
    assert(memory.stores==3 && memory.rates[0][0]==8 && memory.pids[0][0]==46);
    close(master);close(slave);
}
static void overlay() {
    Demo d;Controller fc(d);fc.connect();
    Editor e;e.open(fc,Osd);
    ui::Overlay hud;hud.open(d,true);
    assert(hud.value(1,e)=="$16.29V" && hud.value(14,e)=="#14");
    assert(hud.value(22,e)=="$4.07V" && hud.value(8,e)=="SWIFT");
    hud.demo=false;assert(hud.value(46,e)=="LQ --");
    ui::Canvas c;c.render(e,hud,-1,false,nullptr);auto old=c.pixels;
    put16(hud.cache[Attitude],0,350);c.render(e,hud,-1,false,nullptr);
    assert(old!=c.pixels);
    ui::Camera cam;
    for(int width:{30,53,64}) {
        e.grid.w=width;e.grid.h=width==30?16:width==53?20:32;
        for(int i=0;i<e.grid.count;i++) {
            e.move(i,100,100);
            c.render(e,hud,i,true,cam.output.data());
            e.move(i,-100,-100);
            c.render(e,hud,i,false,nullptr);
        }
    }
    hud.cache.clear();
    for(int i=0;i<90;i++) hud.value(i,e);
}
static void safety() {
    Broken d;Controller fc(d);Editor ed;
    d.items[Api][2]=50;fails([&]{fc.connect();});d.items[Api][2]=48;
    d.items[Status][6]=1;fails([&]{fc.connect();});d.items[Status][6]=0;
    fc.connect();
    ed.open(fc,Rates);ed.fields[0].step(ed.data,1);
    d.items[Status][6]=1;
    fails([&]{ed.save(fc);});fails([&]{fc.calibrate(true);});
    assert(!d.cal && !fc.locked && d.rates[0][0]==7);
    d.items[Status][6]=0;
    d.items[Status][14]=1;
    fails([&]{ed.save(fc);});d.items[Status][14]=0;
    d.rates[0][7]=5;fails([&]{ed.save(fc);});d.rates[0][7]=0;
    d.corrupt=true;fails([&]{ed.save(fc);});assert(fc.uncertain && d.stores==0);
    d.corrupt=false;fails([&]{ed.save(fc);});assert(d.stores==0);
    Broken other; Controller c(other);c.connect();
    ed.open(c,Rates);ed.fields[0].step(ed.data,1);other.refuse=true;
    fails([&]{ed.save(c);});assert(c.uncertain && other.stores==0);
    for(int n=0;n<22;n++) fails([&]{decodeStatus(Bytes(n,0));});
}
static void edit() {
    Demo d;Controller fc(d);Editor e;
    fc.connect();
    for(int api=46;api<=49;api++) {
        fc.api=api;
        d.rates[0].resize(api==46?23:24);
        for(int t=0;t<5;t++) {
            d.rates[0][22]=t;e.open(fc,Rates);
            if(t==3) assert(std::abs(e.speed(0,1)-670)<.001);
            auto copy=e.data;e.fields[6].step(e.data,1);copy[13]++;
            assert(copy==e.data);e.save(fc);
        }
    }
    assert(d.stores==20);
    for(int c:{Deadband,Trim,Pid,Profile}) {
        e.open(fc,c);e.fields[0].step(e.data,c==Trim?-10:1);e.save(fc);
        if(c==Trim) assert(s16(d.items[Trim],0)==-10);
    }
    assert(fc.status().rate==1);
    fc.calibrate(false);assert(d.cal==AccCal);fc.calibrate(true);assert(d.cal==MagCal);
    fc.release();assert(!(fc.status().blocks&(1<<16)));
    for(int x=0;x<64;x++) for(int y=0;y<32;y++) {
        int p=place(0xf800,x,y);
        assert(col(p)==x && row(p)==y && (p&0xf800)==0xf800);
    }
    d.items[Canvas]={53,20};put16(d.items[Osd],12,place(0xf800,31,5));
    e.open(fc,Osd);e.move(1,3,6);e.grid.selected=2;e.toggle(1);
    e.save(fc);assert(u16(d.items[Osd],12)==place(0xe800,34,11));
    e.move(1,100,-100);assert(col(e.pos(1))==52 && row(e.pos(1))==0);
    auto payload=d.items[Osd];payload.resize(165);
    fails([&]{Grid g;g.read(payload,{30,16});});
    for(int i=0;i<int(liveNames.size());i++) assert(!telemetry(fc,i).empty());
}
static void advanced() {
    Demo d; Controller fc(d);fc.connect();enterCli(fc);
    auto opts=parseOptions(d.config);
    assert(opts.size()==6 && !opts.back().editable);
    assert(opts[0].step("999",10)=="1000");
    assert(opts[1].step("SDCARD",-1)=="SPIFLASH");
    vector<string> values;
    for(auto& o:opts) values.push_back(o.value);
    values[0]="10\rsave";fails([&]{applyOptions(fc,opts,values);});
    values[0]="2500";fails([&]{applyOptions(fc,opts,values);});
    values[0]="260";applyOptions(fc,opts,values);assert(!fc.cli);
}
static void camera() {
    ui::Camera c;c.frame.fill(128);
    std::fill_n(c.frame.begin(),320*192,16);c.convert();
    for(auto p:c.output) assert(!p);
    std::fill_n(c.frame.begin(),320*192,235);c.convert();
    for(auto p:c.output) assert(p && p!=65535);
    // Four different luma levels distinguish a half-turn from either mirror.
    const int top=(c.srcH-c.height)/2*c.srcW;
    const int bottom=top+(c.height-1)*c.srcW;
    c.frame[top]=16; c.frame[top+c.width-1]=80;
    c.frame[bottom]=160; c.frame[bottom+c.width-1]=235;
    c.convert();
    assert(c.output.back()==0);
    assert(c.output.front()>c.output[c.width-1]);
    assert(c.output[c.width-1]>c.output[c.output.size()-c.width]);
    assert(c.output[c.output.size()-c.width]>0);
    int fds[2];assert(pipe2(fds,O_NONBLOCK)==0);
    c.fd=fds[0];c.last=now();
    assert(write(fds[1],c.frame.data(),200)==200);
    assert(!c.pollFrame() && c.used==200);
    close(fds[1]);assert(!c.pollFrame() && c.fd==-1);
}
static void orientation() {
    ui::Quad q;
    fails([&]{q.read({0,0});});
    q.read({156,255,25,0,14,1});
    assert(q.roll==-10 && q.pitch==2.5 && q.yaw==270);
    q.pitch=q.roll=q.yaw=0;q.render();
    auto flat=q.rgb;
    q.roll=90;q.render();assert(q.rgb!=flat && q.axes[1].z>.99);
    q.roll=0;q.pitch=90;q.render();assert(q.axes[0].z<-.99);
    q.pitch=0;q.yaw=90;q.render();assert(q.axes[0].y<-.99);
    q.zero=90;q.render();assert(q.rgb==flat);
    for(int a=-180;a<180;a+=10) {
        q.roll=a;q.pitch=a/2;q.yaw=180+a;q.render();
        assert(std::abs(dot(q.axes[0],q.axes[2]))<.001);
        assert(std::abs(dot(q.axes[2],q.axes[2])-1)<.001);
    }
}
int main() {
    serialPort();transportEdits();overlay();safety();edit();advanced();camera();orientation();
    puts("PASS: serial PTY, MSP guards, editing, CLI, telemetry, camera and 3D orientation");
}
