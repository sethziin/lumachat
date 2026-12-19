#pragma once
#include <wrl/client.h>
#include "vendor/libwebp/src/webp/decode.h"
#include "vendor/libwebp/src/webp/demux.h"
using Microsoft::WRL::ComPtr;

struct AnimationFrame { vector<BYTE> pixels; UINT endMs=0; };
struct DecodedAnimation {
    UINT width=0,height=0,duration=0; vector<AnimationFrame> frames;
    size_t memory()const {size_t total=0;for(auto&f:frames)total+=f.pixels.size();return total;}
    size_t frameAt(ULONGLONG time)const {if(frames.size()<2||!duration)return 0;UINT t=(UINT)(time%duration);auto it=upper_bound(frames.begin(),frames.end(),t,[](UINT x,const AnimationFrame&f){return x<f.endMs;});return min((size_t)(it-frames.begin()),frames.size()-1);}
};
static void prepareAnimationSize(DecodedAnimation&out,UINT w,UINT h,UINT frames){double factor=min(1.0,min(64.0/h,512.0/w));factor=min(factor,sqrt((24.0*1024*1024)/(static_cast<double>(w)*h*4*max(1u,frames))));out.width=max(1u,(UINT)floor(w*factor));out.height=max(1u,(UINT)floor(h*factor));}
static void appendFrame(DecodedAnimation&out,const BYTE*src,UINT w,UINT h,UINT delay){
    if(!w||!h||w>2048||h>1024||out.frames.size()>=2000)throw runtime_error("Emote image limit");
    if(!out.width){double factor=min(1.0,min(64.0/h,512.0/w));out.width=max(1u,(UINT)round(w*factor));out.height=max(1u,(UINT)round(h*factor));}
    size_t size=(size_t)out.width*out.height*4;
    if(size*(out.frames.size()+1)>24*1024*1024)throw runtime_error("Emote animation memory limit");
    AnimationFrame f;f.pixels.resize(size);
    if(out.width==w&&out.height==h)memcpy(f.pixels.data(),src,size);
    else for(UINT y=0;y<out.height;y++)for(UINT x=0;x<out.width;x++){
        UINT sx=min(w-1,x*w/out.width),sy=min(h-1,y*h/out.height);
        memcpy(&f.pixels[((size_t)y*out.width+x)*4],src+((size_t)sy*w+sx)*4,4);
    }
    out.duration+=clamp(delay,10u,60000u);f.endMs=out.duration;out.frames.push_back(move(f));
}
static UINT metadataUInt(IWICMetadataQueryReader*r,LPCWSTR key,UINT fallback){
    if(!r)return fallback;PROPVARIANT v;PropVariantInit(&v);UINT n=fallback;
    if(SUCCEEDED(r->GetMetadataByName(key,&v))){if(v.vt==VT_UI1)n=v.bVal;else if(v.vt==VT_UI2)n=v.uiVal;else if(v.vt==VT_UI4)n=v.ulVal;}
    PropVariantClear(&v);return n;
}
static shared_ptr<DecodedAnimation> decodeAnimation(const vector<BYTE>&data){
    if(data.empty())throw runtime_error("Empty emote");auto out=make_shared<DecodedAnimation>();
    if(data.size()>=12&&memcmp(data.data(),"RIFF",4)==0&&memcmp(data.data()+8,"WEBP",4)==0){
        WebPData bytes{data.data(),data.size()};WebPAnimDecoderOptions options;
        if(!WebPAnimDecoderOptionsInit(&options))throw runtime_error("WebP ABI");
        options.color_mode=MODE_bgrA;options.use_threads=1;
        unique_ptr<WebPAnimDecoder,decltype(&WebPAnimDecoderDelete)>decoder(WebPAnimDecoderNew(&bytes,&options),WebPAnimDecoderDelete);
        if(!decoder)throw runtime_error("Invalid WebP");WebPAnimInfo info{};
        if(!WebPAnimDecoderGetInfo(decoder.get(),&info)||!info.canvas_width||!info.canvas_height||info.canvas_width>2048||info.canvas_height>1024||info.frame_count>2000)throw runtime_error("WebP dimensions");
        prepareAnimationSize(*out,info.canvas_width,info.canvas_height,info.frame_count);
        int previous=0;
        while(WebPAnimDecoderHasMoreFrames(decoder.get())){uint8_t*pixels=nullptr;int stamp=0;if(!WebPAnimDecoderGetNext(decoder.get(),&pixels,&stamp))throw runtime_error("WebP frame");UINT delay=stamp>previous?(UINT)(stamp-previous):100u;appendFrame(*out,pixels,info.canvas_width,info.canvas_height,delay);previous=stamp;}
    }else{
        ComPtr<IWICImagingFactory>factory;ComPtr<IWICStream>stream;ComPtr<IWICBitmapDecoder>decoder;
        if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)))||FAILED(factory->CreateStream(&stream))||FAILED(stream->InitializeFromMemory((BYTE*)data.data(),(DWORD)data.size()))||FAILED(factory->CreateDecoderFromStream(stream.Get(),nullptr,WICDecodeMetadataCacheOnLoad,&decoder)))throw runtime_error("WIC emote decoder");
        UINT count=0;decoder->GetFrameCount(&count);if(!count||count>2000)throw runtime_error("Emote frame count");
        GUID container{};decoder->GetContainerFormat(&container);bool gif=IsEqualGUID(container,GUID_ContainerFormatGif)!=0;
        ComPtr<IWICMetadataQueryReader>meta;decoder->GetMetadataQueryReader(&meta);
        ComPtr<IWICBitmapFrameDecode>first;UINT width=0,height=0;if(FAILED(decoder->GetFrame(0,&first))||FAILED(first->GetSize(&width,&height)))throw runtime_error("WIC first frame");
        if(gif){width=metadataUInt(meta.Get(),L"/logscrdesc/Width",width);height=metadataUInt(meta.Get(),L"/logscrdesc/Height",height);}
        if(!width||!height||width>2048||height>1024)throw runtime_error("WIC dimensions");
        prepareAnimationSize(*out,width,height,count);
        vector<BYTE>canvas((size_t)width*height*4),restore;UINT previousDisposal=0,px=0,py=0,pw=0,ph=0;
        for(UINT i=0;i<count;i++){
            if(previousDisposal==2)for(UINT y=py;y<min(height,py+ph);y++)fill_n(canvas.data()+((size_t)y*width+px)*4,(size_t)min(pw,width-px)*4,(BYTE)0);
            else if(previousDisposal==3&&restore.size()==canvas.size())canvas=restore;
            ComPtr<IWICBitmapFrameDecode>frame;ComPtr<IWICFormatConverter>converter;ComPtr<IWICMetadataQueryReader>fm;
            if(FAILED(decoder->GetFrame(i,&frame))||FAILED(factory->CreateFormatConverter(&converter))||FAILED(converter->Initialize(frame.Get(),GUID_WICPixelFormat32bppPBGRA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom)))throw runtime_error("WIC frame");
            UINT fw=0,fh=0;frame->GetSize(&fw,&fh);if(!fw||!fh||fw>2048||fh>1024)throw runtime_error("GIF patch dimensions");
            frame->GetMetadataQueryReader(&fm);UINT left=gif?metadataUInt(fm.Get(),L"/imgdesc/Left",0):0,top=gif?metadataUInt(fm.Get(),L"/imgdesc/Top",0):0;
            UINT disposal=gif?metadataUInt(fm.Get(),L"/grctlext/Disposal",0):0;
            if(left>=width||top>=height||fw>width-left||fh>height-top)throw runtime_error("GIF frame bounds");
            if(disposal==3)restore=canvas;else restore.clear();
            vector<BYTE>patch((size_t)fw*fh*4);if(FAILED(converter->CopyPixels(nullptr,fw*4,(UINT)patch.size(),patch.data())))throw runtime_error("WIC pixels");
            for(UINT y=0;y<fh;y++)for(UINT x=0;x<fw;x++){const BYTE*s=patch.data()+((size_t)y*fw+x)*4;BYTE*d=canvas.data()+((size_t)(top+y)*width+left+x)*4;UINT a=s[3];if(a==255)memcpy(d,s,4);else if(a)for(int k=0;k<4;k++)d[k]=(BYTE)(s[k]+(d[k]*(255-a)+127)/255);}
            UINT delay=gif?metadataUInt(fm.Get(),L"/grctlext/Delay",10):10;delay=delay<2?100:delay*10;
            appendFrame(*out,canvas.data(),width,height,delay);previousDisposal=disposal;px=left;py=top;pw=fw;ph=fh;
        }
    }
    if(out->frames.empty())throw runtime_error("No emote frames");return out;
}
