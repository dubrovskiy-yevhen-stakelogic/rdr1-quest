#pragma once
#include "PerfPanel.h"
#include <cstdio>
#include <string>

namespace rdrvr::diagnostics {
// Painted only when the existing XR menu quad needs an update. The FPS and
// diagnostic displays continue to use their original bitmap font and crop.
class FrontierMenu {
    using Ink=std::uint32_t;
    using Text=std::string_view;
    struct Letter { unsigned char advance,mask[200]; };
    static constexpr Letter font[]={
#include "MenuGlyphs.inc"
    };
    static constexpr Ink paper=0xffdcf2ff,brass=0xff74b4df,muted=0xffa7bdce;
    PerfPanel& panel;
    void bar(int x,int y,int w,int h,Ink ink){
        for(int i=y;i<y+h;++i)std::fill_n(panel.pixels.data()+i*640+x,w,ink);
    }
    static const Letter& glyph(unsigned char c){return font[(c>=32&&c<=126?c:63)-32];}
    static int measure(Text s){int width=0;for(char c:s)width+=glyph(c).advance;return width;}
    static Ink blend(Ink a,Ink b,unsigned f){
        Ink v=0xff000000;
        for(unsigned shift:{0u,8u,16u})v|=((((a>>shift)&255)*(15-f)+((b>>shift)&255)*f)/15)<<shift;
        return v;
    }
    void type(Text s,int x,int y,int limit,Ink ink,int scale=100,bool right=false){
        const int width=measure(s);if(!width||limit<=0)return;
        const int sx=std::min(scale,limit*100/width);
        if(!sx)return;
        if(right)x+=limit-width*sx/100;
        int pen=0;
        for(char c:s){
            auto& g=glyph(c);
            for(int j=0;j<20*scale/100;++j)for(int k=0;k<20*sx/100;++k){
                const int u=(j*100/scale)*20+k*100/sx;
                const unsigned f=(g.mask[u/2]>>(4*(u%2)))&15;
                const int px=x+pen*sx/100+k;
                if(f&&px>=0&&px<640&&y+j>=0&&y+j<446){
                    auto& p=panel.pixels[(y+j)*640+px];p=blend(p,ink,f);
                }
            }
            pen+=g.advance;
        }
    }
    static Text trim(Text s){
        while(!s.empty()&&s.front()==' ')s.remove_prefix(1);
        while(!s.empty()&&s.back()==' ')s.remove_suffix(1);
        return s;
    }
    static std::string clean(Text s){
        std::string out;for(char c:s)if(c>=32)out+=c;
        return out;
    }
    void background(){
        // Dark grain, oxblood sky, a setting sun and two cut-paper mesas.
        unsigned seed=77;
        for(int y=0;y<446;++y)for(int x=0;x<640;++x){
            seed=seed*1664525u+1013904223u;
            unsigned grain=seed>>29;
            Ink color=y<62?blend(0xff111865,0xff235cce,y/5):0xff101317;
            if(y<62){
                if((x-450)*(x-450)+(y-40)*(y-40)<625)color=0xff82c9f3;
                int ridge=56-std::max(0,12-std::abs(x-375)/3)-std::max(0,17-std::abs(x-510)/4);
                if(x>=380&&x<=423)ridge=std::min(ridge,27+std::max(0,std::abs(x-401)-12)*3);
                if(x>=470&&x<=488)ridge=std::min(ridge,34+std::max(0,std::abs(x-479)-4)*4);
                if(y>=ridge-int(grain/4))color=0xff101317;
            }
            panel.pixels[y*640+x]=color+grain*0x10101;
        }
        bar(18,62,604,1,brass);bar(18,398,604,1,brass);
    }
    struct Medium {unsigned char advance,mask[264];};
    static constexpr Medium medium[]={
#include "WelcomeGlyphs.inc"
    };
    static const Medium& letter(unsigned char c){return medium[(c>=32&&c<=126?c:63)-32];}
    static int lineWidth(Text s){int w=0;for(char c:s)w+=letter(c).advance;return w;}
    void line(Text s,int x,int y,Ink ink,int scale=100){
        int pen=0;
        for(char c:s){
            auto& g=letter(c);
            auto sample=[&](int u,int v)->int{
                if(u>=22||v>=24)return 0;
                const int i=v*22+u;
                return (g.mask[i/2]>>(4*(i%2)))&15;
            };
            for(int j=0;j*100<24*scale;++j)for(int k=0;k*100<22*scale;++k){
                const int u=k*100/scale,v=j*100/scale;
                int a=sample(u,v);
                if(scale!=100){
                    const int dx=k*100%scale,dy=j*100%scale;
                    a=((a*(scale-dx)+sample(u+1,v)*dx)*(scale-dy)
                       +(sample(u,v+1)*(scale-dx)+sample(u+1,v+1)*dx)*dy+scale*scale/2)/(scale*scale);
                }
                const int px=x+(pen*scale+50)/100+k-1;
                if(a&&px>=0&&px<640&&y+j>=0&&y+j<446){
                    auto& p=panel.pixels[(y+j)*640+px];p=blend(p,ink,a);
                }
            }
            pen+=g.advance;
        }
    }
    void paintWelcome(Text version,bool boost,bool helper){
        background();
        type("WELCOME",24,6,330,paper,155);
        type("RDR RICH VR MOD",25,38,320,brass,85);
        type(version,502,20,112,paper,115,true);
        line("This is an early build. You may encounter bugs",26,74,paper);
        line("or performance issues.",26,98,paper);
        line("Experimental hand physics",26,134,brass);
        line("To disable it, open Menu > Hands > Hand Physics.",26,158,paper);
        bar(26,192,588,1,0xff3d414c);
        line(boost?"GPU Boost is on":"GPU Boost is off",26,201,boost?brass:0xff699dfa);
        if(!boost){
            line(helper?"Enable it in Menu > Graphics > GPU Boost.":"Run the GPU Boost script or set GPU 7 in QGO.",26,225,paper);
            line("Without boost, turn off SpaceWarp in Menu > Graphics.",26,249,paper);
        }else{
            line("You can adjust GPU Boost in Menu > Graphics.",26,225,paper);
        }
        line("For best performance, keep the charger connected.",26,273,paper);
        line("Hold the left menu button and select Controls.",26,309,paper);
        bar(26,342,588,1,0xff3d414c);
        constexpr Text url="https://github.com/dubrovskiy-yevhen-stakelogic/rdr1-quest";
        line("GitHub",26,357,brass);
        line(url,105,359,paper,std::min(90,51000/lineWidth(url)));
        type("PRESS ANY BUTTON TO CLOSE",26,413,588,brass,90);
    }
    void paint(Text text,unsigned selected,unsigned total){
        const Text original=text;
        std::array<Text,32> lines{};unsigned n=0;
        while(!text.empty()&&n<lines.size()){
            auto e=text.find('\n');lines[n++]=text.substr(0,e);
            if(e==Text::npos)break;
            text.remove_prefix(e+1);
        }
        if(n<3){panel.draw(original);return;}
        const auto header=clean(lines[0]);
        const auto footer=clean(lines[--n]);
        while(n>1&&trim(lines[n-1]).empty())--n;
        unsigned mark=1;
        for(unsigned i=1;i<n;++i)if(lines[i].starts_with("> ")){mark=i;break;}
        background();
        Text title=header,stats;
        auto split=title.find("  ");
        if(split!=Text::npos){stats=trim(title.substr(split));title=title.substr(0,split);}
        const auto eye=stats.find("EYE ");
        if(eye!=Text::npos){
            const auto end=stats.find("  ",eye);
            type(stats.substr(eye,end-eye),25,39,310,brass,78);
            if(end!=Text::npos)stats=trim(stats.substr(end));
        }else type("RED DEAD  /  VR",25,39,300,brass,78);
        if(title.starts_with("MENU / "))title.remove_prefix(7);
        if(title=="MENU")title="MAIN MENU";
        type(title,23,7,330,paper,155);
        type(stats,492,12,126,paper,80,true);
        char index[48];std::snprintf(index,sizeof index,"%02u  /  %02u",selected+1,std::max(total,selected+1));
        type(index,495,34,123,brass,90,true);
        // The source may already be scrolled, or contain group headings.
        // Keep the cursor in the visible block and preserve the final notes.
        const unsigned first=1+std::min((mark-1)/11*11,n>12?n-12:0u);
        for(unsigned i=first;i<n&&i<first+11;++i){
            int y=68+int(i-first)*30;
            bool active=lines[i].starts_with("> ");
            if(active){
                for(int j=0;j<29;++j){
                    const int cut=(j*19+j*j*3)%7;
                    bar(12+cut,y+j,615-cut*2,1,j%6?0xff1926a9:0xff19249d);
                }
                for(int j=-5;j<=5;++j)bar(28-(5-std::abs(j)),y+14+j,11-2*std::abs(j),1,paper);
            }else bar(26,y+29,588,1,0xff242b33);
            auto raw=lines[i];if(raw.starts_with("> ")||raw.starts_with("  "))raw.remove_prefix(2);
            const auto sep=raw.find(PerfPanel::plain);
            if(sep!=Text::npos){
                auto key=clean(raw.substr(0,sep)),val=clean(raw.substr(sep+1));
                type(trim(key),44,y+5,216,paper);
                type(trim(val),268,y+6,336,active?paper:brass,90,true);
            }else{
                auto row=clean(raw);
                type(trim(row),44,y+5,560,active?paper:raw.starts_with(PerfPanel::gold)?brass:muted);
            }
        }
        type(trim(footer),24,413,592,brass,90);
    }
public:
    static void welcome(PerfPanel& panel,Text version,bool boost,bool helper){
        FrontierMenu(panel).paintWelcome(version,boost,helper);
    }
    static void draw(PerfPanel& panel,Text text,unsigned selected,unsigned total){
        static_assert(PerfPanel::width==640&&PerfPanel::height==446);
        FrontierMenu renderer(panel);renderer.paint(text,selected,total);
    }
    explicit FrontierMenu(PerfPanel& p):panel(p){}
};
}
