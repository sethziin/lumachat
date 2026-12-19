#define LUMA_TESTS
#define wWinMain LumaEmbeddedWinMain
#include "../main.cpp"
#include <iostream>
#include "features-tests.h"
int main(int argc,char**argv){wstring fixtures=argc>1?wide(argv[1]):L"tests\\fixtures";CoInitializeEx(nullptr,COINIT_MULTITHREADED);int failed=0;
    auto expect=[&](bool condition,const string&name){cout<<(condition?"PASS ":"FAIL ")<<name<<endl;if(!condition)failed++;};
    for(auto bytes:{vector<BYTE>{},vector<BYTE>{'G','I','F','8','9','a'}}){bool rejected=false;try{decodeAnimation(bytes);}catch(const exception&){rejected=true;}expect(rejected,"Reject empty or truncated image");}
    auto unicode=nativeEmoteSpans(L"\U0001F600 Kappa Kappa","25:2-6,8-12");expect(unicode.size()==2&&unicode[0].start==3&&unicode[0].length==5&&unicode[1].start==9,"Twitch Unicode code-point offsets");
    expect(nativeEmoteSpans(L"Kappa","25:0-99/../:0-4/25:-1-2/25:0-4294967295").empty(),"Reject malformed Twitch ranges");
    expect(nativeEmoteSpans(L"Kappa","25:0-4/26:0-4").size()==1,"Reject overlapping Twitch ranges");
    for(string name:{"twitch-static","bttv-static","twitch-sample","7tv-animated","bttv-animated","bttv-gif","ffz-animated","gif-disposal"}){
        try{auto bytes=readAssetFile(fixtures+L"\\"+wide(name)+L".bin");auto image=decodeAnimation(bytes);bool animated=name!="twitch-static"&&name!="bttv-static";expect(animated?image->frames.size()>1:image->frames.size()==1,name+" frame count "+to_string(image->frames.size()));
            bool changed=false,premultiplied=true,timing=true;for(size_t i=0;i<image->frames.size();i++){auto&f=image->frames[i];if(i&&f.pixels!=image->frames[0].pixels)changed=true;for(size_t j=0;j<f.pixels.size();j+=4)if(f.pixels[j]>f.pixels[j+3]||f.pixels[j+1]>f.pixels[j+3]||f.pixels[j+2]>f.pixels[j+3])premultiplied=false;if(image->frameAt(f.endMs-1)!=i)timing=false;}expect(premultiplied,name+" premultiplied alpha");expect(timing&&image->frameAt(image->duration)==0,name+" frame timing and loop");if(animated)expect(changed,name+" changing pixels");
            if(name=="gif-disposal"){auto pixel=[&](size_t frame,UINT x,UINT y){auto&p=image->frames[frame].pixels;size_t offset=((size_t)y*image->width+x)*4;return vector<BYTE>(p.begin()+offset,p.begin()+offset+4);};expect(pixel(2,0,0)==vector<BYTE>({0,0,0,0}),"GIF restore-background disposal");expect(pixel(3,0,1)==vector<BYTE>({0,0,255,255}),"GIF restore-previous disposal");}
            cout<<"DETAIL "<<name<<" "<<image->width<<"x"<<image->height<<" frames="<<image->frames.size()<<" duration_ms="<<image->duration<<" bytes="<<image->memory()<<endl;
        }catch(const exception&e){expect(false,name+" "+e.what());}
    }
    runFeatureTests(fixtures,expect);
    CoUninitialize();return failed?1:0;
}
