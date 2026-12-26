#pragma once
#include "protocol.hpp"
#include <array>
#include <csignal>
#include <sys/prctl.h>
#include <sys/wait.h>

namespace ui {
struct Camera {
    static constexpr int width=320,height=170,srcW=320,srcH=192;
    std::array<uint8_t,srcW*srcH*3/2> frame{};
    alignas(8) std::array<uint16_t,width*height> output{};
    int fd=-1,logfd=-1;
    std::string error;
    pid_t pid=-1;
    size_t used=0;
    int64_t last=0;
    bool ready=false;
    Camera()=default;
    Camera(const Camera&)=delete;
    ~Camera(){stop();}
    bool active() const {return pid>0;}
    void stop() {
        if(logfd>=0) {close(logfd);logfd=-1;}
        if(fd>=0) close(fd);
        if(pid>0) {
            kill(pid,SIGTERM);
            for(int i=0;i<20 && waitpid(pid,nullptr,WNOHANG)==0;i++) usleep(10000);
            if(waitpid(pid,nullptr,WNOHANG)==0) {kill(pid,SIGKILL);waitpid(pid,nullptr,0);}
        }
        pid=-1;fd=-1;ready=false;used=0;
        frame.fill(0);output.fill(0);
    }
    bool openCamera() {
        stop();
        error="Install rpicam-apps for preview.";
        const char* exe="/usr/bin/rpicam-vid";
        if(access(exe,X_OK)) exe="/usr/bin/libcamera-vid";
        if(access(exe,X_OK)) return false;
        error="Cannot start camera process.";
        int pipefd[2],logs[2];
        if(pipe2(pipefd,O_CLOEXEC)) return false;
        if(pipe2(logs,O_CLOEXEC|O_NONBLOCK)) {close(pipefd[0]);close(pipefd[1]);return false;}
        pid_t parent=getpid();
        pid=fork();
        if(pid==0) {
            prctl(PR_SET_PDEATHSIG,SIGTERM);
            if(getppid()!=parent) _exit(1);
            if(dup2(pipefd[1],STDOUT_FILENO)<0 || dup2(logs[1],STDERR_FILENO)<0) _exit(1);
            execl(exe,exe,"-n","-t","0","--codec","yuv420","--width","320","--height","192",
                "--framerate","10","-o","-",static_cast<char*>(nullptr));
            _exit(1);
        }
        close(logs[1]);logfd=logs[0];
        close(pipefd[1]);fd=pipefd[0];
        if(pid<0 || fcntl(fd,F_SETFL,O_NONBLOCK)<0) {stop();return false;}
        error="Camera stream stopped.";
        last=bf::now();return true;
    }
    void convert() {
        // Use the central 320 x 170 crop and darken it for legible overlays.
        auto clamp=[](int x){return std::clamp(x>>8,0,255)*7/10;};
        for(int y=0;y<height;y++) for(int x=0;x<width;x++) {
            int sx=x,sy=(srcH-height)/2+y;
            int uv=srcW*srcH+sy/2*(srcW/2)+sx/2;
            int l=298*(frame[sy*srcW+sx]-16),u=frame[uv]-128,v=frame[uv+srcW*srcH/4]-128;
            // The CardputerZero sensor is mounted upside down. Rotate the
            // camera layer before the OSD is composited in screen coordinates.
            output[(height-1-y)*width+(width-1-x)]=((clamp(l+409*v)>>3)<<11)|
                 ((clamp(l-100*u-208*v)>>2)<<5)|(clamp(l+516*u)>>3);
        }
        ready=true;
    }
    void diagnostics() {
        char buf[1024];
        while(logfd>=0) {
            auto n=read(logfd,buf,sizeof buf);
            if(n<=0) break;
            std::string msg(buf,n);
            if(msg.find("in use")!=msg.npos || msg.find("busy")!=msg.npos ||
               msg.find("acquire camera")!=msg.npos) error="Camera busy. Close other apps.";
            if(msg.find("no cameras")!=msg.npos) error="No camera detected.";
            if(msg.find("Permission denied")!=msg.npos) error="Camera access denied.";
        }
    }
    bool pollFrame() {
        diagnostics();
        for(int i=0;i<32;i++) {
            auto n=read(fd,frame.data()+used,frame.size()-used);
            if(n<0 && (errno==EAGAIN||errno==EINTR)) break;
            if(n<=0) {diagnostics();stop();return false;}
            used+=n;
            if(used==frame.size()) {
                convert();used=0;last=bf::now();return true;
            }
        }
        if(bf::now()-last>(ready?5000:15000)) {
            error=ready?"Camera stream stalled.":"No frame after 15 seconds.";
            stop();
        }
        return false;
    }
};
} // namespace ui
