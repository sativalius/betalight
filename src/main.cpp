#include "app.hpp"
#include <csignal>
using namespace ui;
static volatile sig_atomic_t running=1;
static void quit(int) {running=0;}

static void screens(App& app,string path) {
    auto snap=[&](string name){app.draw();exportFrame(path+"/"+name+".ppm");};
    auto keys=[&](std::initializer_list<int> sequence){for(int k:sequence) {app.key(k);app.draw();}};
    snap("start");
    keys({KEY_M});snap("home");
    keys({KEY_1,KEY_X,KEY_D});snap("rates");
    keys({KEY_ENTER});snap("review");
    keys({KEY_Y,KEY_ENTER,KEY_2});snap("osd");
    keys({KEY_ENTER,KEY_D,KEY_S});snap("move");
    keys({KEY_ENTER,KEY_B,KEY_Y,KEY_ENTER,KEY_5,KEY_ENTER});snap("receiver");
    keys({KEY_ESC,KEY_ESC,KEY_3});
    app.quad.read({105,0,180,255,18,0});snap("orientation");
    keys({KEY_ENTER});snap("calibrate");
    keys({KEY_Y});snap("timer");
    app.deadline=now();app.nextUpdate=0;app.update();keys({KEY_ENTER,KEY_ENTER});
    keys({KEY_ESC,KEY_ESC,KEY_6,KEY_X,KEY_X,KEY_X,KEY_ENTER,KEY_Y});snap("expert");
    keys({KEY_Z,KEY_V,KEY_T,KEY_X,KEY_ENTER,KEY_D,KEY_ENTER,KEY_Y,KEY_ENTER});
    check(app.page==Start,"Demo key test failed");
}
// Raw RGB565 frames from scripted demo navigation only. No camera or USB access.
static void showcase(App& app) {
    auto show=[&](int count) {
        app.draw();
        for(int i=0;i<count;i++) check(fwrite(pixels,sizeof pixels,1,stdout)==1,"Output closed");
    };
    auto key=[&](int k){app.key(k);};
    key(KEY_M);show(20);
    key(KEY_3);
    for(int i=0;i<64;i++) {
        app.quad.valid=true;
        app.quad.roll=28*sin(i*.14);app.quad.pitch=15*cos(i*.12);app.quad.yaw=i*3;
        show(1);
    }
    key(KEY_ESC);key(KEY_1);key(KEY_X);show(12);
    for(int i=0;i<6;i++) {key(KEY_D);show(3);}
    key(KEY_ENTER);show(17);key(KEY_ESC);key(KEY_ESC);key(KEY_Y);
    key(KEY_2);show(18);key(KEY_ENTER);
    for(int i=0;i<4;i++){key(KEY_D);show(4);}
    key(KEY_ENTER);show(12);key(KEY_V);show(22);
    key(KEY_V);key(KEY_ESC);key(KEY_Y);show(16);
}
static void checkCamera(App& app) {
    app.key(KEY_M);app.key(KEY_2);
    for(int pass=0;pass<2;pass++) {
        app.key(KEY_C);
        int frames=0;auto start=now(),last=start;
        while(running && app.camera.active() && now()-start<18000 && frames<10) {
            pollfd p{app.camera.fd,POLLIN,0};poll(&p,1,30);
            bool redraw=app.update();
            if(redraw) app.draw();
            if(app.camera.ready && app.camera.last!=last && redraw) {
                last=app.camera.last;
                if(++frames==1) printf("First frame in %lld ms\n",(long long)(last-start));
                check(std::equal(app.preview.pixels.begin(),app.preview.pixels.begin()+320*126,
                    pixels+320*22),"OSD canvas mismatch");
            }
        }
        check(frames==10,app.camera.error);
        app.key(KEY_C);
        check(!app.camera.active(),"Camera did not close");
        puts("PASS: ten camera frames rendered through the OSD editor");
    }
}
static void run(App& app,int fd) {
    app.scan();app.draw();
    int64_t esc=0;
    while(running) {
        try {
            pollfd p[]={{fd,POLLIN,0},{app.camera.fd,POLLIN,0}};
            bool dirty=false;
            if(poll(p,2,30)>0 && p[0].revents) {
                input_event event{};
                if(read(fd,&event,sizeof event)!=sizeof event) break;
                if(event.type==EV_KEY) {
                    int k=event.code;
                    if(k==KEY_ESC) {
                        if(event.value==1) esc=now();
                        if(!event.value && esc) {
                            if(now()-esc>=900) break;
                            esc=0;app.key(KEY_ESC);dirty=true;
                        }
                    } else if(event.value==1 || (event.value==2 && !app.search &&
                        (k==KEY_UP||k==KEY_DOWN||k==KEY_LEFT||k==KEY_RIGHT||
                         k==KEY_F||k==KEY_X||k==KEY_A||k==KEY_D||k==KEY_W||k==KEY_S))) {
                        app.key(k);dirty=true;
                    }
                }
            }
            if(esc && now()-esc>=900) break;
            if(app.update()||dirty) app.draw();
        } catch(const Rejected& e) {
            if(app.page==Start || (app.fc && app.fc->uncertain)) app.failure(e.what());
            else {
                if(app.page==Monitor) app.page=Live;
                app.notice("Unavailable",e.what(),"Check firmware and hardware.");
            }
        } catch(const std::exception& e) {app.failure(e.what());}
    }
    app.close();
}
int main(int argc,char** argv) {
    try {
        signal(SIGINT,quit);signal(SIGTERM,quit);
        bool headless=argc==3 && string(argv[1])=="--screens";
        bool cameraTest=argc==2 && string(argv[1])=="--check-camera";
        bool video=argc==2 && string(argv[1])=="--demo-frames";
        init(headless||cameraTest||video);
        App app;
        if(video) showcase(app);
        else if(cameraTest) checkCamera(app);
        else if(headless) screens(app,argv[2]);
        else {
            auto* keyboard=getenv("BETALIGHT_KEYBOARD");
            int fd=open(keyboard?keyboard:"/dev/input/by-path/platform-3f804000.i2c-event",O_RDONLY|O_NONBLOCK|O_CLOEXEC);
            check(fd>=0,"Keyboard not found");
            if(argc==2 && string(argv[1])=="--check-device") {
                int version=0;
                check(ioctl(fd,EVIOCGVERSION,&version)==0,"Invalid keyboard");
                puts("OK: 320x170 RGB565 framebuffer and evdev keyboard");
            } else run(app,fd);
            close(fd);
        }
        lv_deinit();
    } catch(const std::exception& e) {fprintf(stderr,"Betalight: %s\n",e.what());return 1;}
}
