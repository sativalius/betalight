#pragma once
#include "protocol.hpp"
#include <lvgl.h>
#include <linux/fb.h>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <fstream>
#include <cstdlib>

namespace screen {
using namespace bf;
constexpr int W=320,H=170;
constexpr unsigned bg=0x17181b,card=0x292b2e,line=0x42454a,white=0xf4f8ff,
    gray=0xbdbfc4,accent=0xffbb00,amber=0xffcf54,red=0xff806f,blue=0xffcf54;
inline uint16_t pixels[W*H];
inline char* fb=nullptr;
inline int stride=0,offset=0;
inline lv_obj_t* root;
inline void flush(lv_display_t* d,const lv_area_t* area,uint8_t* src) {
    if(fb) for(int y=area->y1;y<=area->y2;y++) {
        int n=(area->x2-area->x1+1)*2;
        memcpy(fb+offset+y*stride+area->x1*2,src,n);
        src+=n;
    }
    lv_display_flush_ready(d);
}
inline void init(bool headless) {
    if(!headless) {
        const char* dev=getenv("LV_LINUX_FBDEV_DEVICE");
        string path=dev?dev:"";
        if(path.empty() && access("/dev/fb_lcd",F_OK)==0) path="/dev/fb_lcd";
        if(path.empty()) {
            std::ifstream devices("/proc/fb");
            for(string id,type;devices>>id>>type;) if(type.find("st7789")!=string::npos || type=="panel-mipi-dbid") {
                path="/dev/fb"+id;break;
            }
        }
        int fd=open(path.c_str(),O_RDWR|O_CLOEXEC);
        fb_fix_screeninfo f{}; fb_var_screeninfo v{};
        check(fd>=0 && ioctl(fd,FBIOGET_FSCREENINFO,&f)==0 && ioctl(fd,FBIOGET_VSCREENINFO,&v)==0,"LCD not found");
        stride=f.line_length; offset=v.yoffset*stride+v.xoffset*2;
        check(v.xres==W && v.yres==H && v.bits_per_pixel==16 && v.red.offset==11 &&
            v.green.offset==5 && v.blue.offset==0 && stride>=W*2 &&
            offset+(H-1)*stride+W*2<=int(f.smem_len),"Requires 320x170 RGB565");
        fb=static_cast<char*>(mmap(nullptr,f.smem_len,PROT_WRITE|PROT_READ,MAP_SHARED,fd,0));
        close(fd);
        check(fb!=MAP_FAILED,"Framebuffer unavailable");
    }
    lv_init();
    lv_tick_set_cb([](){return uint32_t(now());});
    auto* disp=lv_display_create(W,H);
    lv_display_set_color_format(disp,LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(disp,pixels,nullptr,sizeof pixels,LV_DISPLAY_RENDER_MODE_FULL);
    lv_display_set_flush_cb(disp,flush);
    root=lv_screen_active();
    lv_obj_remove_style_all(root);
    lv_obj_remove_flag(root,LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(root,LV_OPA_COVER,0);
    lv_obj_set_style_bg_color(root,lv_color_hex(bg),0);
}
inline void rect(int x,int y,int w,int h,unsigned color,int radius=0) {
    if(w<1||h<1) return;
    auto* obj=lv_obj_create(root);
    lv_obj_remove_style_all(obj);
    lv_obj_remove_flag(obj,LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_pos(obj,x,y); lv_obj_set_size(obj,w,h);
    lv_obj_set_style_bg_color(obj,lv_color_hex(color),0);
    lv_obj_set_style_bg_opa(obj,LV_OPA_COVER,0);
    if(radius) lv_obj_set_style_radius(obj,radius,0);
}
enum Align {Left,Center,Right};
inline void txt(int x,int y,int width,const string& s,unsigned color=white,int size=12,Align align=Left) {
    auto* obj=lv_label_create(root);
    lv_obj_remove_style_all(obj);
    auto font=size==18?&lv_font_montserrat_18:size==14?&lv_font_montserrat_14:
        size==10?&lv_font_montserrat_10:&lv_font_montserrat_12;
    lv_obj_set_style_text_font(obj,font,0);
    lv_obj_set_style_text_color(obj,lv_color_hex(color),0);
    lv_obj_set_style_text_align(obj,align==Left?LV_TEXT_ALIGN_LEFT:align==Right?LV_TEXT_ALIGN_RIGHT:LV_TEXT_ALIGN_CENTER,0);
    lv_label_set_long_mode(obj,LV_LABEL_LONG_MODE_DOTS);
    lv_obj_set_pos(obj,x,y); lv_obj_set_size(obj,width,font->line_height+1);
    lv_label_set_text(obj,s.c_str());
}
inline void center(int y,string s,unsigned color=white,int size=12) {
    txt(5,y,310,s,color,size,Center);
}
inline void start() {lv_obj_clean(root);}
inline void finish() {lv_obj_invalidate(root); lv_refr_now(nullptr);}
inline void exportFrame(string filename) {
    std::ofstream out(filename,std::ios::binary);
    out<<"P6\n320 170\n255\n";
    for(unsigned p:pixels) {
        out.put(char((p>>11)*255/31)); out.put(char(((p>>5)&63)*255/63)); out.put(char((p&31)*255/31));
    }
}
inline void foot(string s) {
    rect(0,148,W,22,card);
    center(152,s,white,12);
}
inline void header(string title,string badge,unsigned color=accent) {
    rect(8,7,3,14,color,1);
    txt(17,5,205,title,white,14);
    txt(224,6,87,badge,color,12,Right);
    rect(8,26,304,1,line);
}
inline int first(int index,int total,int visible) {
    return std::clamp(index-visible/2,0,std::max(0,total-visible));
}
inline void bar(int index,int total,int visible=5,int y=31,int h=112) {
    if(total<=visible) return;
    rect(314,y,3,h,line);
    int thumb=std::max(6,h*visible/total);
    rect(314,y+index*(h-thumb)/(total-1),3,thumb,accent);
}
inline void entry(int row,string name,string value,bool selected,bool changed=false,int top=31) {
    int y=top+23*row;
    if(selected) rect(6,y,304,21,accent,5);
    if(changed) rect(8,y+5,3,11,selected?bg:amber,1);
    txt(15,y+3,value.empty()?284:181,name,selected?bg:white);
    if(!value.empty()) txt(196,y+3,105,value,selected?bg:changed?amber:accent,12,Right);
}
inline void message(string title,string a,string b="",string c="",string hint="OK   Close",unsigned color=amber) {
    start();
    center(14,title,color,18);
    rect(14,44,292,1,line);
    center(58,a);center(85,b,gray);center(109,c,gray);
    foot(hint);
    finish();
}
inline char asciiKey(int key) {
    static const int codes[]={KEY_A,KEY_B,KEY_C,KEY_D,KEY_E,KEY_F,KEY_G,KEY_H,KEY_I,KEY_J,
        KEY_K,KEY_L,KEY_M,KEY_N,KEY_O,KEY_P,KEY_Q,KEY_R,KEY_S,KEY_T,KEY_U,KEY_V,KEY_W,KEY_X,KEY_Y,KEY_Z};
    for(int i=0;i<26;i++) if(codes[i]==key) return 'a'+i;
    if(key>=KEY_1 && key<=KEY_9) return char('1'+key-KEY_1);
    if(key==KEY_0) return '0';
    if(key==70 || key==KEY_SPACE || key==KEY_MINUS) return '_';
    return 0;
}
} // namespace screen
