#pragma once
#include "editor.hpp"
#include <array>
#include <map>

namespace ui {
using namespace bf;

// Only read MSP telemetry. A rejected optional sensor stays unavailable for this session.
struct Overlay {
    std::map<int,Bytes> cache;
    std::array<bool,256> unsupported{};
    int cursor=0;
    bool demo=false;
    void read(Link& io,int id) {
        if(unsupported[id]) return;
        try {cache[id]=io.call(id);}
        catch(const Rejected&) {unsupported[id]=true;cache.erase(id);}
    }
    void refresh(Link& io) {
        constexpr int cycle[]={Analog,Rc,BatteryState,Gps,Altitude,HomeGps,Vtx,Pid};
        read(io,Attitude);
        read(io,cycle[cursor++]);
        cursor%=std::size(cycle);
    }
    void open(Link& io,bool simulated) {
        *this=Overlay{};
        demo=simulated;
        for(int id:{Name,Ids,Status}) read(io,id);
        for(int i=0;i<(demo?8:1);i++) refresh(io);
    }
    const Bytes& get(int id) const {
        static const Bytes none;
        auto it=cache.find(id);
        return it==cache.end()?none:it->second;
    }
    bool mode(int permanentId) const {
        auto& ids=get(Ids);auto& flags=get(Status);
        for(size_t i=0;i<ids.size() && i<32;i++)
            if(ids[i]==permanentId && flags.size()>6+i/8) return flags[6+i/8]&(1<<(i%8));
        return false;
    }
    string value(int id,const Editor& e) const {
        auto& a=get(Analog); auto& b=get(BatteryState); auto& r=get(Rc);
        auto& att=get(Attitude);auto& gps=get(Gps);auto& alt=get(Altitude);
        auto& home=get(HomeGps);auto& v=get(Vtx);auto& pid=get(Pid);auto& st=get(Status);
        bool imperial=e.data.at(2)==0,fix=gps.size()>=16 && gps[0];
        auto dist=[&](double m){return decimal(m*(imperial?3.28084:1),1)+(imperial?"FT":"M");};
        auto volts=[&]{return u16(a,7)/100.;};
        switch(id) {
        case 0:return "!"+(a.size()>=5?to_string(std::min(99,u16(a,3)*100/1023)):string("--"));
        case 1:return "$"+(a.size()>=9?decimal(volts()):"--.--")+"V";
        case 5:case 6:return demo?(id==5?"@04:57":"@03:24"):"@--:--";
        case 7:
            if(st.empty() || get(Ids).empty()) return "--";
            return mode(27)?"FAIL":mode(46)?"RESC":mode(1)?"ANGL":mode(2)?"HOR":mode(29)?"AIR":"ACRO";
        case 8:{
            string out;
            for(auto ch:get(Name)) {
                if(!ch || out.size()>=32) break;
                out+=ch>=32&&ch<127?char(ch):'?';
            }
            return out.empty()?"--":out;
        }
        case 9:return "^"+(r.size()>=8?to_string(std::clamp((u16(r,6)-995)/10,0,100)):string("--"))+"%";
        case 10:return v.size()>3 && v[1]?"B"+to_string(v[1])+":"+to_string(v[2])+":"+to_string(v[3]):"B-:-:-";
        case 11:return (a.size()>=7?decimal(s16(a,5)*.01):"--.--")+"A";
        case 12:return (a.size()>=3?to_string(u16(a,1)):"---")+"MAH";
        case 13:return (fix?decimal(u16(gps,12)*(imperial?.0223694:.036),0):"---")+(imperial?"MPH":"KMH");
        case 14:return "#"+(gps.size()>1?to_string(gps[1]):"--");
        case 15:return alt.size()>=4?dist(int32_t(u32(alt,0))*.01):"--.-";
        case 16:case 17:case 18:{
            string out(1,"RPY"[id-16]);
            for(int i=0;i<3;i++) out+=" "+(pid.size()>=9?to_string(pid[(id-16)*3+i]):"--");
            return out;
        }
        case 19:return (a.size()>=9?decimal(volts()*s16(a,5)*.01,0):"---")+"W";
        case 20:return st.size()>=15?to_string(st[10]+1)+"-"+to_string(st[14]+1):"-/-";
        case 21:return demo?"LOW BATTERY":"WARN --";
        case 22:return "$"+(b.size()>=11 && b[0]?decimal(u16(b,9)*.01/b[0]):"-.--")+"V";
        case 23:case 24:return fix?decimal(int32_t(u32(gps,id==23?6:2))*1e-7,6):"---.------";
        case 26:case 27:return (att.size()==6?decimal(s16(att,id==26?2:0)*.1,1):"--.-")+"*";
        case 28:{
            if(b.size()<6 || !u16(b,1)) return "[--------]";
            int n=std::clamp(8-u16(b,4)*8/u16(b,1),0,8);
            return "["+string(n,'=')+string(8-n,' ')+"]";
        }
        case 29:return st.empty()?"--":mode(0)?"ARMED":"DISARMED";
        case 31:return fix && home.size()>=2?dist(u16(home,0)):"---";
        case 32:return (att.size()==6?to_string((s16(att,4)%360+360)%360):"---")+"*";
        case 33:return alt.size()>=6?dist(s16(alt,4)*.01)+"/S":"--.-/S";
        case 34:{
            if(att.size()!=6) return "----+----";
            string tape="N..:..E..:..S..:..W..:..";
            int i=int(std::round(s16(att,4)/15.));
            return (tape+tape).substr(((i-4)%24+24)%24,9);
        }
        case 35:return "ESC --C";
        case 36:return "---RPM";
        case 37:return "@--:--";
        case 38:return "--/-- --:--";
        case 40:return st.size()>=16 && st.size()>=size_t(24+st[15])?to_string(s16(st,22+st[15]))+"C":"CPU --C";
        case 42:return "-.-G";
        case 46:return demo?"LQ 99":"LQ --";
        case 47:return "----M";
        case 55:return "---DBM";
        case 58:return "---MAH/KM";
        case 61:return "---MW";
        case 62:return "--.-WH";
        case 65:return "--DB";
        case 66:case 67:return "--.-V";
        case 68:return "--MBPS";
        case 69:return "--MS";
        case 71:return "LQ --";
        case 75:return "--C";
        case 77:case 78:case 79:return "--:--.--";
        default:return label(id)+" --";
        }
    }
};

// Original five-column bitmap glyphs. Each byte describes one row, top to bottom.
inline uint64_t glyph(char c) {
    constexpr uint64_t digits[]={
        0x0e11131519110e,0x040c040404040e,0x0e11010204081f,0x1e01010e01011e,
        0x02060a121f0202,0x1f10101e01011e,0x0e10101e11110e,0x1f010204080808,
        0x0e11110e11110e,0x0e11110f01010e};
    constexpr uint64_t letters[]={
        0x0e11111f111111,0x1e11111e11111e,0x0f10101010100f,0x1e11111111111e,
        0x1f10101e10101f,0x1f10101e101010,0x0e11101711110e,0x1111111f111111,
        0x0e04040404040e,0x0702020212120c,0x11121418141211,0x1010101010101f,
        0x111b1515111111,0x11191515131111,0x0e11111111110e,0x1e11111e101010,
        0x0e11111115120d,0x1e11111e141211,0x0f10100e01011e,0x1f040404040404,
        0x1111111111110e,0x111111110a0a04,0x1111111515150a,0x11110a040a1111,
        0x11110a04040404,0x1f01020408101f};
    if(c>='0'&&c<='9')return digits[c-'0'];
    if(c>='a'&&c<='z')c-='a'-'A';
    if(c>='A'&&c<='Z')return letters[c-'A'];
    switch(c) {
    case '$':return 0x0e1f111f1f1f1f; // battery
    case '#':return 0x180c160d0b0603; // satellite
    case '@':return 0x0e041f1517110e; // timer
    case '!':return 0x01010505151515; // signal
    case '^':return 0x040e150404041f;
    case '*':return 0x0c120c00000000;
    case '%':return 0x19190204081313;
    case '-':return 0x0000001f000000;
    case '_':return 0x1f;
    case ':':return 0x00040000000400;
    case '.':return 0x0606;
    case '/':return 0x01010204081010;
    case '[':return 0x07040404040407;
    case ']':return 0x1c04040404041c;
    case '=':return 0x001f1f1f1f1f00;
    case '+':return 0x0004041f040400;
    case ' ':return 0;
    default:return 0x0e110102040004;
    }
}
struct Canvas {
    static constexpr int W=320,H=170;
    alignas(8) std::array<uint16_t,W*H> pixels{};
    int h=126;
    uint16_t ink=0xffff;
    bool outline=false;
    void pixel(int x,int y,uint16_t c) {
        if(x>=0 && x<W && y>=0 && y<h) pixels[y*W+x]=c;
    }
    void mark(int x,int y) {
        if(outline) for(auto [dx,dy]:{std::pair{0,1},{0,-1},{1,0},{-1,0}}) {
            int X=x+dx,Y=y+dy;
            if(X<0||Y<0||X>=W||Y>=h) continue;
            auto& prev=pixels[Y*W+X];
            if(prev!=0xffff && prev!=0xfe00) prev=0;
        }
        pixel(x,y,ink);
    }
    void line(int x,int y,int X,int Y) {
        int n=std::max({1,std::abs(X-x),std::abs(Y-y)});
        for(int i=0;i<=n;i++) mark(x+(X-x)*i/n,y+(Y-y)*i/n);
    }
    void render(const Editor& e,const Overlay& live,int focus,bool full,const uint16_t* video) {
        outline=video!=nullptr;
        h=full?H:126;
        auto g=e.grid;
        auto cx=[&](int i){return i*W/g.w;};
        auto cy=[&](int i){return i*h/g.h;};
        int cw=W/g.w,ch=h/g.h;
        if(video) std::copy_n(video+W*((H-h)/2),W*h,pixels.begin());
        else {
            pixels.fill(0x18e4);
            for(int x=0;x<g.w;x++) for(int y=0;y<h;y++) pixel(cx(x),y,x%5?0x2125:0x31a7);
            for(int y=0;y<g.h;y++) for(int x=0;x<W;x++) pixel(x,cy(y),y%5?0x2125:0x31a7);
        }
        auto item=[&](int id,bool selected) {
            int p=e.pos(id),a=col(p),b=row(p);
            if(a>=g.w || b>=g.h) return;
            int x=cx(a),y=cy(b),u=x+cw/2,v=y+ch/2;
            auto& att=live.get(Attitude);
            ink=selected?0xfe00:0xffff;
            if(selected) {
                for(int i=0;i<W;i+=3) pixel(i,y,0x93e0);
                for(int i=0;i<h;i+=3) pixel(x,i,0x93e0);
                line(x,y,x+cw-1,y);line(x,y,x,y+ch-1);
            }
            if(id==2) {
                int m=cx(a+1)+cw/2;
                line(x,v,m-4,v);line(m+4,v,cx(a+3)-1,v);
                line(m,v-2,m,v+2);line(m-2,v,m+2,v);
            } else if(id==3 && att.size()==6) {
                double slope=std::tan(std::clamp(s16(att,0)/10.,-70.,70.)*.017453293);
                for(int dx=-4;dx<=4;dx++){
                    double off=-s16(att,2)/72.-slope*dx;
                    if(std::abs(off)<=4) {
                        int Y=cy(b+4)+ch/2+int(std::round(off*ch));
                        line(cx(a+dx),Y,cx(a+dx+1)-2,Y);
                    }
                }
            } else if(id==4) {
                for(int sign:{-1,1}) {
                    int X=u+sign*cx(7);
                    for(int i=-3;i<=3;i++) line(X,v+cy(i),X-sign*3,v+cy(i));
                    line(X,v,X-sign*cw,v);
                }
            } else if(id==57 && g.frameW>=2 && g.frameH>=2) {
                int X=cx(a+g.frameW)-1,Y=cy(b+g.frameH)-1;
                line(x,y,X,y);line(x,Y,X,Y);line(x,y,x,Y);line(X,y,X,Y);
            } else if((id==48 || id==49) && g.stickMode>=1 && g.stickMode<=4) {
                int w=cx(7)-2,t=cy(5)-2;
                line(x,y+t/2,x+w,y+t/2);line(x+w/2,y,x+w/2,y+t);
                auto& rc=live.get(Rc);
                if(rc.size()>=8) {
                    bool left=id==48;
                    int horizontal=(left==(g.stickMode<=2))?2:0;
                    int vertical=(left==(g.stickMode%2==0))?3:1;
                    auto scale=[&](int i,int n){return std::clamp(u16(rc,2*i)-1000,0,1000)*n/1000;};
                    int X=x+scale(horizontal,w),Y=y+t-scale(vertical,t);
                    for(int j=-2;j<=2;j++) line(X-2,Y+j,X+2,Y+j);
                }
            } else if(id==30 && att.size()==6 && live.get(HomeGps).size()>=4 &&
                      !live.get(Gps).empty() && live.get(Gps)[0]) {
                double rad=(s16(live.get(HomeGps),2)-s16(att,4))*.017453293;
                int X=u+int(4*sin(rad)),Y=v-int(4*cos(rad));
                line(2*u-X,2*v-Y,X,Y);
                for(int s:{-1,1}) line(X,Y,u+int(s*3*cos(rad)),v+int(s*3*sin(rad)));
            } else {
                auto text=live.value(id,e);
                int gh=std::clamp(ch,5,8),gw=std::min(cw-1,7);
                for(char c:text) {
                    if(a>=g.w) break;
                    auto bits=glyph(c);
                    int X=cx(a++)+(cw-gw)/2,Y=y+(ch-gh)/2;
                    for(int j=0;j<gh;j++) for(int i=0;i<gw;i++) {
                        int shift=(6-int(std::round(j*6./(gh-1))))*8+4-int(std::round(i*4./(gw-1)));
                        if((bits>>shift)&1) mark(X+i,Y+j);
                    }
                }
            }
        };
        for(int i=0;i<g.count;i++) if(i!=focus && (e.pos(i)&g.flag())) item(i,false);
        if(focus>=0) item(focus,true);
    }
};
} // namespace ui
