#include "app.hpp"
int main() {
    using namespace ui;
    init(true);
    App app;
    app.connect(true);
    app.key(KEY_3);
    for(int i=0;i<80;i++) {
        float t=6.283185307f*i/80;
        Bytes data(6);
        put16(data,0,int(std::round(285*sinf(2*t))));
        put16(data,2,int(std::round(185*sinf(3*t))));
        put16(data,4,(360+int(std::round(50*sinf(t))))%360);
        app.quad.read(data);
        app.draw();
        exportFrame("build/preview/"+to_string(100+i)+".ppm");
    }
    app.close();
    lv_deinit();
}
