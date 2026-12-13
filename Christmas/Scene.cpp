// SPDX-License-Identifier: Apache-2.0
#include "Scene.h"
#include <algorithm>
#include <cmath>
#include <new>

namespace demo {
namespace {
constexpr float tau=6.283185307f;
int sat(int n) { return std::max(0,std::min(255,n)); }
uint16_t rgb(int r,int g,int b) {
    return uint16_t((sat(r)>>3)<<11 | (sat(g)>>2)<<5 | (sat(b)>>3));
}
uint16_t blend(uint16_t a,uint16_t b,int t) {
    t=sat(t);
    int s=256-t;
    return uint16_t((((a&0xf800)*s+(b&0xf800)*t)>>8 & 0xf800) |
                    (((a&31)*s+(b&31)*t)>>8 & 31) |
                    (((a&0x07e0)*s+(b&0x07e0)*t)>>8 & 0x07e0));
}
const uint16_t ink=rgb(12,7,26),gold=rgb(255,188,55);
const uint16_t red=rgb(227,35,69),wine=rgb(147,19,58),ice=rgb(166,213,248),white=0xffff;
struct Colors { uint16_t sky,haze,aurora,light; };
const Colors themes[]={
    {rgb(8,18,65),rgb(64,124,187),rgb(41,255,190),rgb(255,230,108)},
    {rgb(38,13,77),rgb(195,97,163),rgb(255,149,208),rgb(124,252,255)},
    {rgb(5,38,64),rgb(60,164,168),rgb(160,245,245),rgb(255,155,83)}
};
}
bool Scene::begin(int w,int h) {
    if (w<160 || w>480 || h<90 || h>270) return false;
    pixels_.reset(new(std::nothrow) uint16_t[W*H]);
    if (!pixels_) return false;
    w_=w; h_=h; carry_=tick_=0; gx_=gy_=0; paused_=false; theme_=wave_=0;
    draw();
    return true;
}
void Scene::tilt(float x,float y) {
    if (paused_) return;
    gx_=std::max(-1.f,std::min(1.f,x*config::TiltGain));
    gy_=std::max(-1.f,std::min(1.f,y*config::TiltGain));
}
void Scene::action() { if (!paused_) wave_=112; }
void Scene::update(uint32_t dt) {
    if (!paused_) {
        // A full cycle clears any manual wave.
        if (dt>=8000) wave_=(tick_>=120 && tick_<232)?232-int(tick_):0;
        carry_+=dt%8000;
        while (carry_>=25) {
            carry_-=25;
            tick_=(tick_+1)%320;
            if (wave_) --wave_;
            if (tick_==120 && !wave_) wave_=112;
        }
    }
    if (pixels_) draw();
}
void Scene::composeRows(int y,int count,uint16_t* out,bool swap) const {
    if (!out || !pixels_ || y<0 || y>=h_ || count<1 || count>h_-y) return;
    for (int j=y;j<y+count;j++) {
        const auto* row=pixels_.get()+(j*H/h_)*W;
        for (int i=0;i<w_;i++) {
            uint16_t c=row[i*W/w_];
            *out++=swap?uint16_t((c<<8)|(c>>8)):c;
        }
    }
}
void Scene::dot(int x,int y,uint16_t c) {
    if (unsigned(x)<W && unsigned(y)<H) pixels_[y*W+x]=c;
}
void Scene::box(int x,int y,int w,int h,uint16_t c) {
    int a=std::max(0,x),b=std::min(W+0,x+w);
    if (a>=b) return;
    for (int j=std::max(0,y);j<std::min(H+0,y+h);j++)
        std::fill(pixels_.get()+j*W+a,pixels_.get()+j*W+b,c);
}
void Scene::line(int x,int y,int u,int v,uint16_t c,int width) {
    int n=std::max(1,std::max(std::abs(x-u),std::abs(y-v)));
    for (int i=0;i<=n;i++) box(x+(u-x)*i/n-width/2,y+(v-y)*i/n-width/2,width,width,c);
}
void Scene::oval(int x,int y,int rx,int ry,uint16_t c) {
    for (int j=-ry;j<=ry;j++) {
        int r=int(rx*std::sqrt(1.f-float(j*j)/(ry*ry))+.4f);
        box(x-r,y+j,2*r+1,1,c);
    }
}
void Scene::tree(float p) {
    const int cx=97;
    const auto& col=themes[theme_];
    oval(cx,111,51,7,rgb(121,168,224));
    box(cx-5,95,11,16,rgb(96,44,37));
    // Four overlapping fans of branches, with snow on the tips.
    for (int level=3;level>=0;--level) {
        int base=43+19*level,w=18+9*level,h=27+4*level;
        for (int x=-w;x<=w;x++) {
            float u=float(std::abs(x))/w;
            int y0=base-h+int(h*(1.3f*u-.3f*u*u))-5;
            int y1=base+int(3*std::cos(.48f*x))-int(4*u*u);
            for (int y=y0;y<=y1;y++) {
                int shade=130-40*x/w-(y-y0)*2+int(16*std::cos(.48f*x));
                uint16_t c=rgb(5,shade,54+shade/3);
                if (y1-y<3 && u>.2f) c=blend(ice,white,200-int(90*u));
                else if (y1-y<5) c=rgb(10,79,79);
                dot(cx+x,y,c);
            }
        }
        // The bulbs follow a hanging cable and light in sequence.
        for (int x=-9*(level+1);x<=9*(level+1);x++) {
            int y=base-8-x*x*6/(w*w);
            dot(cx+x,y,rgb(255,191,63));
        }
        for (int j=-level-1;j<=level+1;j++) {
            int x=j*9,y=base-8-x*x*6/(w*w);
            int k=j+level*5+4;
            int pulse=int(130+123*std::sin(p*5+k*1.8f));
            uint16_t bulb=k%3==0?rgb(255,65,112):k%3==1?col.light:rgb(81,225,255);
            oval(cx+x,y,4,4,blend(rgb(12,104,72),bulb,pulse/2));
            oval(cx+x,y,2,2,blend(bulb,white,pulse/2));
            dot(cx+x-1,y-1,white);
        }
        if (level) for (int side:{-1,1}) {
            int x=cx+side*(level*6-1),y=base-15;
            oval(x,y,3,3,wine); oval(x,y-1,3,2,red); dot(x-1,y-2,white);
        }
    }
    // A five-point star with a pulsing halo.
    for (int y=-12;y<=12;y++) for (int x=-12;x<=12;x++) {
        int d=x*x+y*y;
        if (d>=144) continue;
        auto& v=pixels_[(16+y)*W+cx+x];
        v=blend(v,gold,(144-d)*int(132+50*std::sin(p*4))/144);
    }
    static const char* star[]={
        "       #       ","       #       ","      ###      ","      ###      ",
        "     #####     ","###############","  ###########  ","   #########   ",
        "    #######    ","   #########   ","   #### ####   ","  ###     ###  ","  #         #  "};
    for (int j=0;j<13;j++) for (int i=0;i<15;i++)
        if (star[j][i]=='#') dot(cx+i-7,9+j,j<7?rgb(255,249,153):gold);
    auto present=[&](int x,int y,int r,int h,uint16_t wrap,uint16_t ribbon) {
        oval(x,y+1,r+3,2,rgb(120,165,216));
        box(x-r,y-h,2*r,h,wrap);
        box(x,y-h,r,h,blend(wrap,ink,55));
        box(x-r-1,y-h,2*r+2,4,wrap);
        box(x-r-1,y-h+4,2*r+2,1,blend(wrap,ink,60));
        box(x-2,y-h,4,h,ribbon);
        for (int side:{-1,1}) {
            oval(x+side*3,y-h-2,3,2,ribbon);
            dot(x+side*3,y-h-2,wrap);
        }
    };
    present(66,117,11,17,red,gold);
    present(82,122,9,13,rgb(64,178,198),wine);
    present(121,117,10,19,rgb(142,78,194),gold);
    present(134,122,10,12,gold,red);
}

void Scene::snowman(float p) {
    const int cx=184,cy=65+int(1.6f*std::sin(2*p));
    const uint16_t wood=rgb(100,50,45),pink=rgb(255,143,156);
    oval(cx,119,33,5,rgb(121,171,221));
    // The mitten swings around the elbow with an eased lift and return.
    float t=wave_/112.f,lift=std::sin(t*tau*.5f);
    float angle=.45f-lift*(1.47f+.58f*std::sin(t*tau*3));
    int elbow=90-int(9*lift);
    int x=cx+24+int(16*std::cos(angle)),y=elbow+int(16*std::sin(angle));
    line(cx+11,97,cx+24,elbow,wood,3);
    line(cx+24,elbow,x,y,wood,3);
    oval(x,y,5,6,red); oval(x-4,y-1,2,3,red);
    line(cx-13,92,cx-31,101,wood,3);
    oval(cx-31,101,5,5,red);
    oval(cx,98,24,23,ice); oval(cx-2,96,22,21,white);
    for (int j=0;j<3;j++) oval(cx,94+8*j,2,2,ink);
    box(cx+9,83,8,21,wine);
    for (int j=0;j<3;j++) box(cx+9,88+j*6,8,3,red);
    oval(cx,cy+18,21,6,wine);
    box(cx-18,cy+15,36,6,red);
    for (int j=-14;j<=14;j+=8) box(cx+j,cy+15,3,6,gold);
    oval(cx,cy,20,19,ice); oval(cx-1,cy-1,19,18,white);
    for (int side:{-1,1}) {
        int eye=cx+side*9;
        if (tick_%160>=73 && tick_%160<=79) line(eye-2,cy,eye+2,cy,ink,2);
        else {
            oval(eye,cy-1,3,4,ink); dot(eye-1,cy-3,white);
        }
        oval(cx+side*13,cy+5,4,2,pink);
    }
    for (int j=-6;j<=6;j++) dot(cx+j,cy+10-j*j/10,ink);
    for (int i=0;i<10;i++) box(cx-i,cy+i/3,1,5-i/2,rgb(255,119,17));
    // Clip the knitted cap at the brim so it stays above the eyes.
    for (int j=0;j<=16;j++) {
        int r=int(18*std::sqrt(1-j*j/256.f)+.5f);
        box(cx-r,cy-15-j,2*r+1,1,wine);
        if (r>2) box(cx-r+1,cy-15-j,2*r-3,1,red);
    }
    for (int i=-13;i<=13;i+=6) {
        line(cx+i-3,cy-20,cx+i,cy-23,white);
        line(cx+i,cy-23,cx+i+3,cy-20,white);
    }
    oval(cx,cy-13,21,5,ice); box(cx-20,cy-16,41,5,white);
    oval(cx-3,cy-33,6,6,ice); oval(cx-4,cy-34,5,5,white);
}
void Scene::draw() {
    float p=tick_*tau/320;
    const auto& col=themes[theme_];
    for (int y=0;y<H;y++) box(0,y,W,1,y<90?blend(col.sky,col.haze,y*3):ice);
    // The aurora flows in two waves above the distant pines.
    for (int x=0;x<W;x++) {
        int base=38+int(10*std::sin(p+.046f*x)+6*std::sin(2*p+.082f*x));
        int glow=125+int(50*std::sin(.13f*x+p*3));
        for (int j=-27;j<=6;j++) {
            if (base+j<0) continue;
            auto& v=pixels_[(base+j)*W+x];
            v=blend(v,col.aurora,glow*(j<0?27+j:27-4*j)/27);
        }
    }
    for (int i=1;i<=29;i++) {
        int x=(i*167)%W,y=(i*31)%49+3;
        int r=std::sin(i+p*3)>.7f?2:0;
        line(x-r,y,x+r,y,white); line(x,y-r,x,y+r,white);
    }
    for (int j=0;j<2;j++) for (int i=0;i<20;i++) {
        int x=(i*37+19*j)%W,h=17+(i*19+5*j)%30;
        int base=82+9*j;
        for (int k=0;k<h;k++) {
            int w=k/5+k%9/3;
            box(x-w,base-h+k,2*w+1,1,j?rgb(21,64,100):rgb(53,99,148));
        }
    }
    // Warm cabin and chimney smoke.
    for (int j=0;j<6;j++) {
        float a=std::fmod(tick_/320.f*2+j/6.f,1.f);
        int x=43+int(6*a*std::sin(5*a+p)),y=58-int(24*a);
        int r=1+int(3*a);
        for (int u=-r;u<=r;u++) for (int v=-r;v<=r;v++) if (u*u+v*v<=r*r) {
            auto& px=pixels_[(y+v)*W+x+u];
            px=blend(px,white,int(126*(1-a)));
        }
    }
    box(40,56,7,18,wine); box(39,55,9,3,white);
    box(10,73,43,23,rgb(133,58,66));
    for (int j=0;j<=20;j++) {
        int w=j*5/4;
        box(31-w,54+j,2*w+1,1,wine);
        box(30-w,52+j,5,4,white); box(29+w,52+j,5,4,white);
    }
    oval(31,67,4,4,gold);
    box(27,79,9,16,ink); dot(33,86,gold);
    for (int x:{15,40}) {
        box(x,78,8,10,rgb(255,199+int(30*std::sin(p*3)),71));
        box(x+3,78,1,10,wine); box(x,82,8,1,wine); box(x-1,88,10,2,white);
    }
    oval(37,114,105,22,white); oval(216,112,107,27,ice);
    oval(123,135,170,35,rgb(222,241,255));
    tree(p);
    snowman(p);
    // Fixed flake seeds keep the eight-second loop continuous.
    for (int i=1;i<=122;i++) {
        int speed=i%3+1;
        float fall=std::fmod(i*.618034f+tick_*speed/320.f,1.f);
        int y=int(fall*139)-2;
        int x=(i*107+int(5*std::sin(p*speed+i)+gx_*(fall-.5f)*80)+W)%W;
        x+=int(gy_*4*std::cos(p+i));
        if (x>164 && x<205 && y>55 && y<82) continue;
        if (i%10==0) {
            line(x-1,y,x+1,y,white); line(x,y-1,x,y+1,white);
        } else dot(x,y,i%3?white:ice);
    }
}
}
