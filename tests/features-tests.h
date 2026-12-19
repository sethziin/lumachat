#pragma once
static void runFeatureTests(const wstring&fixtures,const function<void(bool,const string&)>&expect){
    auto approximately=[](float a,float b){return fabsf(a-b)<.02f;};
    auto pose=effectPose(FxFlipX|FxFlipY,0);expect(pose.scaleX==-1&&pose.scaleY==-1,"FFZ horizontal and vertical flips");
    expect(approximately(effectPose(FxRotate,750).angle,180),"FFZ spin 1500ms period");
    expect(approximately(effectPose(FxRotate|FxSlide,750).angle,0),"FFZ slide overrides spin");
    expect(approximately(effectPose(FxAppear,0).scaleX,0)&&approximately(effectPose(FxAppear,2000).scaleX,1),"FFZ appear keyframes");
    expect(approximately(effectPose(FxLeave,0).scaleX,1)&&fabsf(effectPose(FxLeave,2900).scaleY)<.1f,"FFZ leave keyframes");
    expect(approximately(effectPose(FxAppear|FxLeave,2500).scaleX,1)&&approximately(effectPose(FxAppear|FxLeave,3000).scaleX,1)&&fabsf(effectPose(FxAppear|FxLeave,5900).scaleY)<.1f,"FFZ combined enter and leave 6000ms cycle");
    expect(effectPose(FxBounce,125).bounceX>1&&effectPose(FxBounce,126).bounceX<-1,"FFZ bounce orientation switches without fading");
    expect(!approximately(effectPose(FxJam,0).angle,effectPose(FxJam,300).angle),"FFZ jam motion varies over time");
    expect(!approximately(effectPose(FxShake,0).x,effectPose(FxShake,20).x),"FFZ hyper shake keyframes");
    vector<BYTE>input={32,64,96,128,0,0,255,255,0,0,0,0},output;
    bool alpha=true;
    for(unsigned flags:{(unsigned)FxRainbow,(unsigned)FxHyperRed,(unsigned)FxCursed,(unsigned)FxGreyscale,(unsigned)FxSepia,(unsigned)(FxRainbow|FxHyperRed|FxCursed)}){
        filterPixels(input,output,flags,500);for(size_t i=0;i<output.size();i+=4)if(output[i+3]!=input[i+3]||output[i]>output[i+3]||output[i+1]>output[i+3]||output[i+2]>output[i+3])alpha=false;
    }
    expect(alpha,"FFZ filters preserve premultiplied alpha");
    filterPixels(vector<BYTE>{0,0,255,255},output,FxRainbow,500);expect(output[1]>80&&output[2]<5,"FFZ hue rotation uses CSS color matrix");
    filterPixels(vector<BYTE>{50,100,200,255},output,FxCursed,0);expect(output[0]==output[1]&&output[1]==output[2],"FFZ cursed grayscale filter");
    filterPixels(vector<BYTE>{200,200,200,255},output,FxHyperRed,0);expect(output[2]>output[1]&&output[1]>=output[0],"FFZ hyper filter produces red contrast");

    auto personalBytes=readAssetFile(fixtures+L"\\..\\metadata\\personal-set.json");
    auto ffzBytes=readAssetFile(fixtures+L"\\..\\metadata\\ffz-global.json");
    auto personal=nlohmann::json::parse(personalBytes),ffz=nlohmann::json::parse(ffzBytes);
    auto personalEntries=parseSevenCatalog(personal,true),effects=parseFfzCatalog(ffz);
    expect(!personalEntries.empty(),"7TV accepts provider-approved personal emotes");
    auto pending=personal;for(auto&e:pending["emotes"])e["data"]["state"]={"LISTED"};expect(parseSevenCatalog(pending,true).empty(),"7TV excludes unapproved personal emotes");
    for(auto&e:pending["emotes"])e["data"]["state"]={"PERSONAL","NO_PERSONAL"};expect(parseSevenCatalog(pending,true).empty(),"7TV respects denied personal-use state");
    expect(personalSetEligible(4)&&personalSetEligible(11)&&!personalSetEligible(0),"7TV normal and special personal set classification");
    expect(effects.count("ffzX")&&effects.at("ffzX").effects==(FxHidden|FxFlipX)&&effects.at("ffzHyper").effects==(FxHidden|FxHyperRed|FxShake),"FFZ parses original provider modifier flags");

    emoteService=make_unique<EmoteService>(nullptr,L"build\\test-cache",false);
    emoteService->testCatalog("7tv-personal-set","owner-set",personalEntries);emoteService->testAuthor("71092938",{"owner-set"});
    EmoteSpec spec;string alias=personalEntries.begin()->first;
    expect(emoteService->lookup("test-room",alias,spec,"71092938"),"Personal alias resolves for its entitled author");
    expect(!emoteService->lookup("test-room",alias,spec,"another-author"),"Personal alias never leaks to another author");
    expect(!emoteService->lookup("test-room",alias,spec),"Personal alias never becomes a channel-global emote");
    emoteService->testCatalog("ffz","",effects);

    bool drawing=SUCCEEDED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,&factory))&&SUCCEEDED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),(IUnknown**)&writeFactory));
    if(drawing){auto properties=RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE,PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED),96,96);drawing=SUCCEEDED(factory->CreateDCRenderTarget(&properties,&drawTarget));}
    expect(drawing,"Native DirectWrite layout test setup");
    if(drawing){
        expect(initializeAppFonts(writeFactory,L"fonts"),"Private Inter collection loads without installing system fonts");
        IDWriteFontFamily*family=nullptr;IDWriteFont*font=nullptr;UINT familyIndex=0;BOOL exists=FALSE;
        bool semibold=appFontCollection&&SUCCEEDED(appFontCollection->FindFamilyName(L"Inter",&familyIndex,&exists))&&exists&&SUCCEEDED(appFontCollection->GetFontFamily(familyIndex,&family))&&SUCCEEDED(family->GetFirstMatchingFont(DWRITE_FONT_WEIGHT_SEMI_BOLD,DWRITE_FONT_STRETCH_NORMAL,DWRITE_FONT_STYLE_NORMAL,&font))&&font->GetWeight()==DWRITE_FONT_WEIGHT_SEMI_BOLD;
        expect(semibold,"Inter uses the real embedded Semibold face");if(font)font->Release();if(family)family->Release();
        HDC screen=GetDC(nullptr),dc=CreateCompatibleDC(screen);BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=32;info.bmiHeader.biHeight=-32;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;void*bits=nullptr;HBITMAP bitmap=CreateDIBSection(screen,&info,DIB_RGB_COLORS,&bits,nullptr,0);auto previous=SelectObject(dc,bitmap);RECT bounds{0,0,32,32};drawTarget->BindDC(dc,&bounds);
        auto load=[&](string key,string name){auto image=make_unique<AnimatedImage>();image->data=decodeAnimation(readAssetFile(fixtures+L"\\"+wide(name)+L".bin"));emoteImages[key]=move(image);};
        load("twitch:25","twitch-static");load("ffz:720508","ffz-modifier");
        {
            Message message;message.name=L"tester";message.room="test-room";message.color=col(0xFFFFFF);message.body=L"Kappa ffzX ffzY ffzW ffzBounce";message.emoteTag="25:0-4";
            auto*layout=layoutMessage(message,300);expect(layout&&message.prepared->emotes.size()==1,"Hidden FFZ modifiers are consumed instead of drawn as placeholders");
            if(layout){auto&emote=message.prepared->emotes.front();expect(emote.effects==(FxHidden|FxFlipX|FxFlipY|FxGrowX|FxBounce),"FFZ chains compose target flags");expect(emote.width>40&&emote.boxWidth>=emote.width,"Wide modifier reserves actual layout space");layout->Release();}
        }
        {
            Message message;message.name=L"tester";message.room="test-room";message.color=col(0xFFFFFF);message.body=L"Kappa text ffzX";message.emoteTag="25:0-4";auto*layout=layoutMessage(message,300);
            expect(layout&&message.prepared->emotes.size()==2&&message.prepared->emotes[0].effects==0&&message.prepared->emotes[1].effects==0,"Ordinary text breaks modifier chains; standalone modifier shows its real image");if(layout)layout->Release();
        }
        {
            Message message;message.name=L"tester";message.room="test-room";message.color=col(0xFFFFFF);message.body=L"Kappa ffzX ffzX";message.emoteTag="25:0-4";auto*layout=layoutMessage(message,300);expect(layout&&message.prepared->emotes.size()==1&&message.prepared->emotes[0].effects==(FxHidden|FxFlipX),"Repeated effect is applied once");if(layout)layout->Release();
        }
        {
            Message message;message.name=L"tester";message.room="test-room";message.color=col(0xFFFFFF);message.body=L"Kappa ffzW Kappa ffzW Kappa ffzW Kappa ffzW";message.emoteTag="25:0-4,11-15,22-26,33-37";auto*layout=layoutMessage(message,130);bool wraps=false,inside=true;
            if(layout){DWRITE_TEXT_METRICS metrics{};layout->GetMetrics(&metrics);wraps=metrics.lineCount>1;for(auto&emote:message.prepared->emotes){float x=0,y=0;DWRITE_HIT_TEST_METRICS hit{};layout->HitTestTextPosition(emote.position,FALSE,&x,&y,&hit);if(x+emote.boxWidth>130.1f)inside=false;}layout->Release();}
            expect(wraps&&inside,"Modified emotes wrap without clipping the reserved width");
        }
        {
            IDWriteTextFormat*format=nullptr;IDWriteTextLayout*layout=nullptr;writeFactory->CreateTextFormat(appFontFamily(),appFontCollection,DWRITE_FONT_WEIGHT_NORMAL,DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,10,L"pt-BR",&format);writeFactory->CreateTextLayout(L"line one\nline two",17,format,30,100,&layout);ID2D1SolidColorBrush*oldBrush=brush;drawTarget->CreateSolidColorBrush(col(0xFFFFFF),&brush);drawTarget->BeginDraw();drawTarget->Clear(col(0,0));lineBackdrops(layout,6,3);HRESULT painted=drawTarget->EndDraw();auto*pixel=(BYTE*)bits;bool uniform=SUCCEEDED(painted);for(int row=4;row<27;row++){BYTE backdropAlpha=pixel[(row*32+8)*4+3];uniform&=backdropAlpha>=177&&backdropAlpha<=180;}expect(uniform,"Wrapped message backdrop has one uniform alpha without stacked dark seams");brush->Release();brush=oldBrush;layout->Release();format->Release();
        }
        emoteImages.clear();drawTarget->Release();drawTarget=nullptr;releaseAppFonts(writeFactory);writeFactory->Release();writeFactory=nullptr;factory->Release();factory=nullptr;SelectObject(dc,previous);DeleteObject(bitmap);DeleteDC(dc);ReleaseDC(nullptr,screen);
    }
    emoteService.reset();
}

