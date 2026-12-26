#include "app.hpp"
namespace ui {
void App::drawEditor() {
    header(title,mode(),demo?amber:accent);
    int n=ed.fields.size();
    if(ed.cmd==Rates && sel<12) {
        int axis=sel/4;
        for(int i=axis*4;i<axis*4+4;i++) {
            int y=33+(i%4)*23;
            bool active=i==sel,dirty=ed.value(i,ed.data)!=ed.value(i,ed.base);
            if(active) rect(6,y,180,21,accent,4);
            txt(12,y+3,97,ed.fields[i].name,active?bg:white);
            txt(106,y+3,74,ed.value(i,ed.data),active?bg:dirty?amber:accent,12,Right);
        }
        rect(192,33,117,91,card,6);
        for(int i=0;i<5;i++) {
            rect(201+i*24,41,1,55,line);
            rect(201,41+i*13,97,1,line);
        }
        double top=std::max(100.,std::ceil(ed.speed(axis,1)/100)*100.);
        int last=94;
        for(int i=0;i<=48;i++) {
            int py=94-int(std::round(52*ed.speed(axis,i/48.)/top));
            rect(201+i*2,py,2,std::max(2,last-py+2),accent);
            last=py;
        }
        txt(194,101,113,(ed.data[22]==4?"~ ":"")+decimal(ed.speed(axis,1),0)+" deg/s",white,12,Center);
        bar(sel,n,4,34,88);
    } else {
        int i0=first(sel,n,4);
        if(ed.cmd==Rates) i0=std::max(i0,12);
        for(int i=i0;i<std::min(n,i0+4);i++)
            entry(i-i0,ed.fields[i].name,ed.value(i,ed.data),sel==i,ed.value(i,ed.base)!=ed.value(i,ed.data));
        bar(sel,n,4,33,88);
    }
    bool changed=ed.data!=ed.base;
    txt(10,128,212,"Original   "+ed.value(sel,ed.base)+(ed.value(sel,ed.base)!=ed.value(sel,ed.data)?"   U undo":""),gray);
    txt(222,128,88,changed?"Modified":to_string(sel+1)+" / "+to_string(n),changed?amber:gray,12,Right);
    foot("F/X Select   A/D +/-   Q/E x10   OK Review");
}
void App::drawOSD() {
    auto g=ed.grid;
    if(matches.empty()) {
        header("Find  "+query+"_","0");
        center(71,"No matches");foot("Z Search    ESC Clear filter");return;
    }
    idx=matches[sel];
    int p=ed.pos(idx);
    bool on=p&g.flag();
    preview.render(ed,overlay,fullscreen?-1:idx,fullscreen,camera.ready?camera.output.data():nullptr);
    auto* img=lv_canvas_create(root);
    lv_canvas_set_buffer(img,preview.pixels.data(),Canvas::W,preview.h,LV_COLOR_FORMAT_RGB565);
    lv_obj_set_pos(img,0,fullscreen?0:22);
    if(fullscreen) return;
    string left=search?"Find  "+query+"_":"P"+to_string(g.selected)+"  "+label(idx);
    rect(0,0,4,22,accent);
    txt(9,3,155,left,white,left.size()>19?10:12);
    string state=camera.active()&&!camera.ready?"Starting...":moving?"Move":on?"On":"Off";
    txt(160,4,153,state+"  "+to_string(col(p))+","+to_string(row(p))+
        (ed.data==ed.base?"":" *")+"   "+(demo?"DEMO":"USB"),accent,10,Right);
    rect(0,148,W,22,card);
    string hint=search?"Type name    OK Select    ESC Clear":moving?"WASD Move     OK Place     ESC Undo     C Camera":
        "F/X Pick  Space On/off  OK Move  C Cam  V View  B Save";
    center(153,hint,white,10);
}
void App::drawExpert() {
    header(search?"Find  "+query+"_":"Expert  /  "+(query.empty()?"CLI":query),demo?"DEMO":to_string(matches.size()),amber);
    if(matches.empty()) center(75,"No matches");
    else {
        int begin=first(sel,matches.size(),3);
        for(int i=begin;i<std::min(int(matches.size()),begin+3);i++) {
            auto j=matches[i];
            entry(i-begin,options[j].name,values[j],sel==i,options[j].value!=values[j]);
        }
        bar(sel,matches.size(),3,32,65);
        int j=matches[sel];auto& o=options[j];
        txt(10,103,300,o.name+"   "+o.scope,blue,12);
        string bounds=!o.editable?"Read only":o.values.empty()?to_string(o.lo)+" ... "+to_string(o.hi):"Choice list";
        txt(10,124,300,"Was  "+o.value+"     "+bounds,gray);
    }
    foot(search?"Type name    OK Select    ESC Clear":"Z Find    F/X Select    A/D +/-    OK Review");
}
void App::draw() {
    if(modal!=None) return;
    start();
    switch(page) {
        case Start:
            header("Betalight","OFFLINE",amber);
            txt(10,37,300,"Connect your flight controller",white,14,Center);
            center(60,"USB in Host mode   /   Remove props",gray);
            rect(26,86,268,31,accent,7);
            center(93,ports.empty()?"OK    Scan USB":"OK    Connect   "+ports[port].substr(5),bg,14);
            if(!usbHint.empty()) center(124,usbHint,amber);
            else center(124,ports.size()>1?"A / D    Select USB port":"Disarm before connecting",gray);
            foot("R Reconnect     M Demo     Hold ESC Quit");
            break;
        case Home: {
            header("Betalight",mode(),demo?amber:accent);
            const char* symbols[]={LV_SYMBOL_SHUFFLE,LV_SYMBOL_EYE_OPEN,LV_SYMBOL_GPS,
                LV_SYMBOL_SETTINGS,LV_SYMBOL_BARS,LV_SYMBOL_LIST};
            for(int i=0;i<6;i++) {
                int x=7+(i%3)*103,y=32+(i/3)*48;
                bool focus=i==tile;
                rect(x,y,98,43,focus?accent:card,6);
                txt(x+6,y+5,16,to_string(i+1),focus?bg:gray,10);
                txt(x,y+4,98,symbols[i],focus?bg:accent,14,Center);
                txt(x+1,y+23,96,tiles[i],focus?bg:white,12,Center);
            }
            txt(9,129,160,"BF "+fc->version,gray);
            txt(170,129,140,"PID "+to_string(status.pid+1)+"     Rates "+to_string(status.rate+1),blue,12,Right);
            foot("WASD   Select    OK   Open    ESC   Unlink");
            break;
        }
        case Live: case More: {
            header(page==More?"More":"Live data",mode(),demo?amber:accent);
            auto& menu=page==More?more:liveNames;
            int begin=first(sub,menu.size(),5);
            for(int i=begin;i<std::min(int(menu.size()),begin+5);i++) {
                entry(i-begin,menu[i],LV_SYMBOL_RIGHT,i==sub);
            }
            bar(sub,menu.size());foot("F/X   Select       OK   Open       ESC   Back");break;
        }
        case Monitor: {
            header(liveNames[livePage],mode(),demo?amber:accent);
            int begin=first(sel,rows.size(),5);
            for(int i=begin;i<std::min(int(rows.size()),begin+5);i++) {
                auto& r=rows[i];
                if(livePage==0) {
                    int y=36+23*(i-begin);
                    txt(10,y,65,r.first,sel==i?accent:white);
                    rect(77,y+4,170,7,line,3);
                    int n=std::clamp(std::atoi(r.second.c_str())-1000,0,1000);
                    rect(77,y+4,170*n/1000,7,sel==i?accent:blue,3);
                    rect(162,y+1,1,13,white);txt(250,y,55,r.second,white,12,Right);
                } else entry(i-begin,r.first,r.second,sel==i);
            }
            bar(sel,rows.size());foot("F/X   Scroll        ESC   Back");break;
        }
        case Edit: drawEditor();break;
        case Layout: drawOSD();break;
        case Advanced: drawExpert();break;
        case Review: {
            header(demo?"Demo review":"Review changes",to_string(review+1)+" / "+to_string(diff.size()),amber);
            int begin=first(review,diff.size(),4);
            for(int i=begin;i<std::min(begin+4,int(diff.size()));i++)
                txt(10,34+22*(i-begin),300,diff[i],i==review?accent:white,diff[i].size()>39?10:12);
            center(126,previous==Advanced?"Remove props. Saving reboots the FC.":"Remove props. Turn ARM switch off.",amber);
            foot("F/X Scroll   ESC Back   Y Confirm");break;
        }
        case Calibration: case Timer: {
            bool timer=page==Timer;
            int remaining=std::max(0,int((deadline-now()+999)/1000));
            header(timer?calibration[sub]+"   "+to_string(remaining)+" s":"Calibrate  /  3D",mode());
            if(quad.valid) {
                quad.render();
                auto* img=lv_canvas_create(root);
                lv_canvas_set_buffer(img,quad.rgb.data(),Quad::w,Quad::h,LV_COLOR_FORMAT_RGB565);
                lv_obj_set_pos(img,6,29);
                txt(11,31,86,"FRONT",accent,10);
                txt(108,130,54,"REAR",red,10,Right);
            } else txt(6,76,160,"No attitude data",gray,12,Center);
            const char* names[]={"Roll","Pitch","Yaw"};
            float angles[]={quad.roll,quad.pitch,quad.yaw};
            for(int i=0;i<3;i++) {
                txt(176,31+i*18,53,names[i],gray);
                txt(226,31+i*18,81,quad.valid?decimal(angles[i],i==2?0:1)+" deg":"--",white,12,Right);
            }
            if(timer) {
                txt(169,94,145,sub?"Rotate all axes":"Hold still",accent,14,Center);
                rect(177,122,130,7,line,3);
                rect(177,122,130*(1-remaining/(sub?45.:5.)),7,accent,3);
                foot(sub?"Keep turning    /    R Center view":"Keep level and still    /    R Center view");
            } else {
                for(int i=0;i<3;i++) {
                    int y=85+20*i;
                    if(i==sub) rect(172,y,141,19,accent,4);
                    bool available=status.sensors&(i==1?4:1);
                    txt(177,y+2,130,calibration[i]+(available?"":"  -"),i==sub?bg:available?white:gray);
                }
                foot("F/X Select   OK Open   R Center   ESC Back");
            }
            break;
        }
        case Help:
            header("Controls",mode());
            center(35,"W/S or F/X   Select a row");
            center(57,"A/D   Adjust     Q/E   Ten steps");
            center(79,"U   Undo selected value");
            center(101,"OK   Review    Y   Confirm");
            center(123,"Hold ESC   Quit app",accent);
            foot("ESC   Back");break;
    }
    finish();
}
} // namespace ui
