#pragma once
// Native adaptation of FFZ's modifier flags/keyframes (Apache-2.0).
// Copyright 2016 Dan Salvato LLC. See LICENSE.ffz.txt and THIRD-PARTY.md.
enum FfzEffect : unsigned {
    FxHidden=1, FxFlipX=2, FxFlipY=4, FxGrowX=8, FxSlide=16,
    FxAppear=32, FxLeave=64, FxRotate=128, FxRotate90=256,
    FxGreyscale=512, FxSepia=1024, FxRainbow=2048, FxHyperRed=4096,
    FxShake=8192, FxCursed=16384, FxJam=32768, FxBounce=65536, FxNoSpace=131072
};
static constexpr unsigned FilterEffects=FxGreyscale|FxSepia|FxRainbow|FxHyperRed|FxCursed;
static constexpr unsigned MovingEffects=FxSlide|FxAppear|FxLeave|FxRotate|FxRainbow|FxShake|FxJam|FxBounce;
struct EffectPose {float x=0,y=0,scaleX=1,scaleY=1,angle=0,bounceX=1,bounceY=1;};
struct EffectKey {float percent,x,sx,sy,y;};
static EffectKey interpolateEffect(const vector<EffectKey>&keys,float percent){
    if(percent<=keys.front().percent)return keys.front();
    for(size_t i=1;i<keys.size();i++)if(percent<=keys[i].percent){auto&a=keys[i-1];auto&b=keys[i];float t=(percent-a.percent)/(b.percent-a.percent);return {percent,a.x+(b.x-a.x)*t,a.sx+(b.sx-a.sx)*t,a.sy+(b.sy-a.sy)*t,a.y+(b.y-a.y)*t};}
    return keys.back();
}
static EffectPose effectPose(unsigned flags,ULONGLONG ms,float unit=1){
    EffectPose pose;if(flags&FxFlipX)pose.scaleX=-1;if(flags&FxFlipY)pose.scaleY=-1;if(flags&FxRotate90)pose.angle=90;
    if((flags&FxRotate)&&!(flags&FxSlide))pose.angle+=360.f*static_cast<float>(ms%1500)/1500;
    static const vector<EffectKey>appear={{0,-18,0,0,0},{19.99f,-18,0,0,0},{20,-18,.1f,.1f,0},{25,-16,.2f,.2f,.6f},{30,-14,.3f,.3f,-4},{35,-12,.4f,.4f,.6f},{40,-10,.5f,.5f,-4},{45,-8,.6f,.6f,2},{50,-6,.7f,.7f,-3},{55,-4,.8f,.8f,2},{60,-2,.9f,.9f,-3},{65,0,1,1,0},{100,0,1,1,0}};
    static const vector<EffectKey>leave={{0,0,1,1,0},{39.99f,0,1,1,0},{40,0,-.9f,.9f,-3},{45,-2,-.8f,.8f,2},{50,-4,-.7f,.7f,-3},{55,-6,-.6f,.6f,2},{60,-8,-.5f,.5f,-4},{65,-10,-.4f,.4f,.6f},{70,-12,-.3f,.3f,-4},{75,-14,-.2f,.2f,.6f},{80,-16,-.1f,.1f,0},{85,-18,-.01f,0,0},{100,-18,0,0,0}};
    if(flags&(FxAppear|FxLeave)){bool combined=(flags&(FxAppear|FxLeave))==(FxAppear|FxLeave);bool leaving=combined?(ms%6000>=3000):(flags&FxLeave)!=0;float percent=100.f*static_cast<float>(ms%3000)/3000;auto key=interpolateEffect(leaving?leave:appear,percent);pose.x+=key.x*unit;pose.y+=key.y*key.sy*unit;pose.scaleX*=key.sx;pose.scaleY*=key.sy;}
    if(flags&FxShake){static const vector<EffectKey>shake={{0,1,1,1,1},{10,-1,1,1,-2},{20,-3,1,1,0},{30,3,1,1,2},{40,1,1,1,-1},{50,-1,1,1,2},{60,-3,1,1,1},{70,3,1,1,1},{80,-1,1,1,-1},{90,1,1,1,2},{100,1,1,1,-2}};auto key=interpolateEffect(shake,static_cast<float>(ms%100));pose.x+=key.x*unit;pose.y+=key.y*unit;}
    if(flags&FxJam){struct Jam{float x,y,angle;};static const Jam keys[]={{-2,-2,-6},{-1.5f,-2,-8},{1,-1.5f,-8},{3,2.5f,-6},{3,4,-2},{2,4,3},{1,4,3},{-.5f,3,2},{-1.25f,1,0},{-1.75f,-.5f,-2},{-2,-2,-5}};float f=static_cast<float>(ms%600)/60;int i=min(9,(int)f);float t=f-static_cast<float>(i);pose.x+=(keys[i].x+(keys[i+1].x-keys[i].x)*t)*unit;pose.y+=(keys[i].y+(keys[i+1].y-keys[i].y)*t)*unit;pose.angle+=keys[i].angle+(keys[i+1].angle-keys[i].angle)*t;}
    if(flags&FxBounce){static const vector<EffectKey>bounce={{0,0,.8f,1,0},{10,0,.9f,.8f,0},{20,0,1,.4f,0},{25,0,1.2f,.3f,0},{25.001f,0,-1.2f,.3f,0},{30,0,-1,.4f,0},{40,0,-.9f,.8f,0},{50,0,-.8f,1,0},{60,0,-.9f,.8f,0},{70,0,-1,.4f,0},{75,0,-1.2f,.3f,0},{75.001f,0,1.2f,.3f,0},{80,0,1,.4f,0},{90,0,.9f,.8f,0},{100,0,.8f,1,0}};auto key=interpolateEffect(bounce,static_cast<float>(ms%500)/5);pose.bounceX=key.sx;pose.bounceY=key.sy;}
    return pose;
}
struct FilterColor {float r,g,b;};
static FilterColor clampFilter(FilterColor c){return {clamp(c.r,0.f,1.f),clamp(c.g,0.f,1.f),clamp(c.b,0.f,1.f)};}
static FilterColor filterMatrix(FilterColor c,const float m[9]){return clampFilter({m[0]*c.r+m[1]*c.g+m[2]*c.b,m[3]*c.r+m[4]*c.g+m[5]*c.b,m[6]*c.r+m[7]*c.g+m[8]*c.b});}
static FilterColor brightness(FilterColor c,float factor){return clampFilter({c.r*factor,c.g*factor,c.b*factor});}
static FilterColor contrast(FilterColor c,float factor){return clampFilter({(c.r-.5f)*factor+.5f,(c.g-.5f)*factor+.5f,(c.b-.5f)*factor+.5f});}
static FilterColor greyscale(FilterColor c){float v=.2126f*c.r+.7152f*c.g+.0722f*c.b;return {v,v,v};}
static FilterColor sepia(FilterColor c){static const float m[]={.393f,.769f,.189f,.349f,.686f,.168f,.272f,.534f,.131f};return filterMatrix(c,m);}
static FilterColor saturation(FilterColor c,float s){float m[]={.213f+.787f*s,.715f-.715f*s,.072f-.072f*s,.213f-.213f*s,.715f+.285f*s,.072f-.072f*s,.213f-.213f*s,.715f-.715f*s,.072f+.928f*s};return filterMatrix(c,m);}
static FilterColor hueRotate(FilterColor c,float degrees){float angle=degrees*3.14159265359f/180,cs=cosf(angle),sn=sinf(angle);float m[]={.213f+cs*.787f-sn*.213f,.715f-cs*.715f-sn*.715f,.072f-cs*.072f+sn*.928f,.213f-cs*.213f+sn*.143f,.715f+cs*.285f+sn*.140f,.072f-cs*.072f-sn*.283f,.213f-cs*.213f-sn*.787f,.715f-cs*.715f+sn*.715f,.072f+cs*.928f+sn*.072f};return filterMatrix(c,m);}
static void filterPixels(const vector<BYTE>&source,vector<BYTE>&result,unsigned effects,ULONGLONG ms){result=source;for(size_t i=0;i+3<source.size();i+=4){BYTE alpha=source[i+3];if(!alpha){result[i]=result[i+1]=result[i+2]=0;continue;}FilterColor c{static_cast<float>(source[i+2])/alpha,static_cast<float>(source[i+1])/alpha,static_cast<float>(source[i])/alpha};if(effects&FxGreyscale)c=greyscale(c);if(effects&FxSepia)c=sepia(c);if(effects&FxHyperRed){c=brightness(c,.2f);c=sepia(c);c=brightness(c,2.2f);c=contrast(c,3);c=saturation(c,8);}if(effects&FxCursed)c=contrast(brightness(greyscale(c),.7f),2.5f);if(effects&FxRainbow)c=hueRotate(c,360.f*static_cast<float>(ms%2000)/2000);c=clampFilter(c);result[i]=(BYTE)round(c.b*alpha);result[i+1]=(BYTE)round(c.g*alpha);result[i+2]=(BYTE)round(c.r*alpha);}}
