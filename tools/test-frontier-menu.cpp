// Host check. Build with C++20 and native/src on the include path.
#include "diagnostics/FrontierMenu.h"
#include "runtime/ModVersion.h"
#include <cassert>
#include <memory>

int main(){
    using namespace rdrvr::diagnostics;
    auto panel=std::make_unique<PerfPanel>();
    for(bool boost:{false,true})for(bool helper:{false,true}){
        FrontierMenu::welcome(*panel,rdrvr::runtime::modVersion,boost,helper);
        // The project URL stays on one line with space before the right edge.
        unsigned first=640,last=0;
        for(unsigned y=350;y<394;++y)for(unsigned x=100;x<640;++x){
            if((panel->pixels[y*640+x]&255)>128){
                first=std::min(first,x);last=std::max(last,x);
                assert(y>=357&&y<382);
            }
        }
        assert(first<110&&last>580&&last<615);
    }
    for(unsigned count:{1u,11u,12u,16u,23u,25u}){
        for(unsigned selected=0;selected<count;++selected){
            std::string page="MENU / GRAPHICS  EYE 1600X1600  36.0 FPS  72 HZ\n";
            for(unsigned i=0;i<count;++i){
                page+=i==selected?"> ":"  ";
                page+=PerfPanel::blue;
                page+="TEST ROW        ";
                page+=PerfPanel::plain;
                page+=std::string(34,'W')+"\n";
            }
            page+="\n\nB: BACK";
            FrontierMenu::draw(*panel,page,selected,count);
            // Exactly one selected row, inside the body and clear of the footer.
            unsigned red=0;
            for(unsigned y=0;y<PerfPanel::height;++y){
                const auto p=panel->pixels[y*PerfPanel::width+40];
                if(p==0xff1926a9||p==0xff19249d){assert(y>=68&&y<398);++red;}
            }
            assert(red==29);
        }
    }
}
