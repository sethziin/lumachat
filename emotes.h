#pragma once
#include "animation.h"
#include "effects.h"

struct EmoteSpec {string key,url,provider,code,restriction;bool zeroWidth=false;int priority=0;unsigned effects=0;bool modifier=false;};
struct EmoteSpan {UINT start=0,length=0;EmoteSpec emote;};
static bool emoteIdValid(const string&id){return !id.empty()&&id.size()<120&&all_of(id.begin(),id.end(),[](unsigned char c){return isalnum(c)||c=='_'||c=='-';});}
static EmoteSpec twitchEmote(const string&id){return {"twitch:"+id,"https://static-cdn.jtvnw.net/emoticons/v2/"+id+"/default/dark/2.0","twitch",{}, {},false,1000};}
static vector<UINT> codePointOffsets(const wstring&body){vector<UINT>offsets;for(UINT i=0;i<(UINT)body.size();i++){offsets.push_back(i);if(body[i]>=0xD800&&body[i]<=0xDBFF&&i+1<body.size()&&body[i+1]>=0xDC00&&body[i+1]<=0xDFFF)i++;}offsets.push_back((UINT)body.size());return offsets;}
static vector<EmoteSpan> nativeEmoteSpans(const wstring&body,const string&tags){
    vector<EmoteSpan>result;auto offsets=codePointOffsets(body);stringstream groups(tags);string group;
    while(getline(groups,group,'/')){size_t colon=group.find(':');if(colon==string::npos)continue;string id=group.substr(0,colon);if(!emoteIdValid(id))continue;stringstream ranges(group.substr(colon+1));string range;
        while(getline(ranges,range,',')){size_t dash=range.find('-');if(dash==string::npos)continue;try{size_t aEnd=0,bEnd=0;auto a=stoul(range.substr(0,dash),&aEnd),b=stoul(range.substr(dash+1),&bEnd);if(aEnd!=dash||bEnd!=range.size()-dash-1||a>b||a>=offsets.size()-1||b>=offsets.size()-1)continue;result.push_back({offsets[a],offsets[b+1]-offsets[a],twitchEmote(id)});}catch(...){}}
    }
    sort(result.begin(),result.end(),[](auto&a,auto&b){return a.start<b.start;});UINT end=0;result.erase(remove_if(result.begin(),result.end(),[&](auto&s){if(s.start<end)return true;end=s.start+s.length;return false;}),result.end());return result;
}
static bool emoteUrlAllowed(const string&url){static const vector<string>prefixes={"https://static-cdn.jtvnw.net/emoticons/","https://cdn.7tv.app/emote/","https://cdn.7tv.io/emote/","https://cdn.betterttv.net/emote/","https://cdn.frankerfacez.com/emote/"};return any_of(prefixes.begin(),prefixes.end(),[&](const string&p){return url.rfind(p,0)==0;});}
static vector<BYTE> fetchEmoteUrl(const string&url){if(!emoteUrlAllowed(url))throw runtime_error("Unknown emote host");size_t slash=url.find('/',8);return httpsGet(wide(url.substr(8,slash-8)),wide(url.substr(slash)));}
struct ReadyEmote {EmoteSpec spec;shared_ptr<DecodedAnimation>animation;};
struct EmoteUpdates {vector<ReadyEmote>images;vector<string>logs;};

static map<string,EmoteSpec>parseSevenCatalog(const nlohmann::json&j,bool personal=false){map<string,EmoteSpec>items;if(!j.contains("emotes")||!j["emotes"].is_array())return items;for(auto&e:j["emotes"]){try{auto&d=e.at("data");if(personal){bool approved=false,denied=false;if(d.contains("state")&&d["state"].is_array())for(auto&state:d["state"]){if(state=="PERSONAL")approved=true;if(state=="NO_PERSONAL"||state=="DISALLOWED_PERSONAL")denied=true;}if(!approved||denied)continue;}auto&host=d.at("host");string base=host.value("url",string{});if(base.rfind("//",0)==0)base="https:"+base;string file;for(auto&f:host.at("files")){string name=f.value("name",string{});if(name=="2x.webp"){file=name;break;}if(name=="1x.webp")file=name;}if(file.empty())continue;EmoteSpec spec;spec.key="7tv:"+e.at("id").get<string>();spec.code=e.at("name").get<string>();spec.url=base+"/"+file;spec.provider="7tv";spec.zeroWidth=(d.value("flags",0)&256)!=0||(e.value("flags",0)&1)!=0;spec.priority=30;if(!spec.code.empty()&&spec.code.size()<150&&emoteUrlAllowed(spec.url)&&items.size()<6000)items[spec.code]=move(spec);}catch(...){}}return items;}
static bool personalSetEligible(unsigned flags){return (flags&4)!=0||(flags&8)!=0;}
static bool twitchUserIdValid(const string&id){return !id.empty()&&id.size()<=25&&all_of(id.begin(),id.end(),[](char c){return c>='0'&&c<='9';});}
static map<string,EmoteSpec>parseFfzCatalog(const nlohmann::json&j){map<string,EmoteSpec>items;if(j.contains("sets")&&j["sets"].is_object())for(auto&set:j["sets"])if(set.contains("emoticons"))for(auto&e:set["emoticons"]){try{if(e.value("hidden",false))continue;EmoteSpec spec;spec.key="ffz:"+to_string(e.at("id").get<unsigned>());spec.provider="ffz";spec.code=e.at("name").get<string>();spec.priority=10;bool modifier=e.value("modifier",false);int flags=e.value("modifier_flags",0);spec.modifier=modifier;spec.effects=(unsigned)flags;spec.zeroWidth=modifier;auto&urls=e.contains("animated")&&e["animated"].is_object()?e["animated"]:e.at("urls");string url=urls.contains("2")?urls.at("2").get<string>():urls.at("1").get<string>();if(url.rfind("//",0)==0)url="https:"+url;spec.url=url;if(e.contains("animated")&&e["animated"].is_object()&&spec.url.size()>5&&spec.url.substr(spec.url.size()-5)!=".webp")spec.url+=".webp";if(!spec.code.empty()&&emoteUrlAllowed(spec.url))items[spec.code]=move(spec);}catch(...){}}
return items;}
class EmoteService {
    mutex mu;condition_variable cv;bool quit=false;deque<function<void()>>jobs;vector<thread>workers;
    map<string,map<string,EmoteSpec>>catalogs;set<string>requested,channels;
    struct PersonalUser {vector<string>sets;ULONGLONG checked=0,lastUse=0;bool loading=false;};
    map<string,PersonalUser>personalUsers;deque<string>personalPending;bool personalRunning=false;ULONGLONG lastPersonalRequest=0;map<string,ULONGLONG>personalSetLoaded;
    map<string,ULONGLONG>retryAfter;EmoteUpdates updates;wstring cache;HWND window;
    void queue(function<void()>job,bool priority=false){lock_guard<mutex>l(mu);if(quit)return;if(priority)jobs.push_front(move(job));else jobs.push_back(move(job));cv.notify_one();}
    void note(string message){lock_guard<mutex>l(mu);updates.logs.push_back(move(message));PostMessageW(window,WM_APP+4,0,0);}
    nlohmann::json jsonData(const string&name,const wstring&host,const wstring&path){
        wstring file=cache+L"\\"+wide(name)+L".json";vector<BYTE>data;
        try{data=httpsGet(host,path);auto j=nlohmann::json::parse(data);if(!j.is_object()&&!j.is_array())throw runtime_error("Emote catalog");writeAssetFile(file,data);return j;}catch(...){data=readAssetFile(file);if(data.empty())throw;return nlohmann::json::parse(data);}
    }
    void install(const string&provider,const string&room,map<string,EmoteSpec>entries){size_t size=entries.size();{lock_guard<mutex>l(mu);catalogs[provider+"|"+room]=move(entries);}note("EMOTE_CATALOG "+provider+" room="+(room.empty()?"global":room)+" count="+to_string(size));}
    static void put(map<string,EmoteSpec>&items,EmoteSpec spec){if(spec.code.empty()||spec.code.size()>150||!emoteUrlAllowed(spec.url)||items.size()>6000)return;items[spec.code]=move(spec);}
    void seven(const string&room,const string&id){
        auto j=jsonData("7tv-"+(room.empty()?"global":room),L"7tv.io",room.empty()?L"/v3/emote-sets/global":L"/v3/users/twitch/"+wide(id));
        if(!room.empty()){if(!j.contains("emote_set")||!j["emote_set"].is_object()){install("7tv",room,{});return;}j=j["emote_set"];}
        install("7tv",room,parseSevenCatalog(j));
    }
    void bttv(const string&room,const string&id){
        auto j=jsonData("bttv-"+(room.empty()?"global":room),L"api.betterttv.net",room.empty()?L"/3/cached/emotes/global":L"/3/cached/users/twitch/"+wide(id));
        map<string,EmoteSpec>items;auto accept=[&](const nlohmann::json&list){if(!list.is_array())return;for(auto&e:list){try{EmoteSpec spec;string eid=e.at("id").get<string>();if(!emoteIdValid(eid))continue;spec.key="bttv:"+eid;spec.url="https://cdn.betterttv.net/emote/"+eid+"/2x.webp";spec.provider="bttv";spec.code=e.at("code").get<string>();spec.zeroWidth=e.value("modifier",false);spec.priority=20;if(e.contains("restrictions")&&e["restrictions"].is_object())spec.restriction=e["restrictions"].value("emoticonSet",string{});put(items,move(spec));}catch(...){}}};
        if(room.empty())accept(j);else{if(j.contains("sharedEmotes"))accept(j["sharedEmotes"]);if(j.contains("channelEmotes"))accept(j["channelEmotes"]);}install("bttv",room,move(items));
    }
    void ffz(const string&room,const string&id){
        auto j=jsonData("ffz-"+(room.empty()?"global":room),L"api.frankerfacez.com",room.empty()?L"/v1/set/global":L"/v1/room/id/"+wide(id));
        install("ffz",room,parseFfzCatalog(j));
    }
    void personalBatch(){for(;;){vector<string>ids;{unique_lock<mutex>l(mu);if(quit)return;if(personalPending.empty()){personalRunning=false;return;}ULONGLONG now=GetTickCount64();if(lastPersonalRequest&&now-lastPersonalRequest<500)cv.wait_for(l,chrono::milliseconds(500-(now-lastPersonalRequest)),[&]{return quit;});if(quit)return;while(!personalPending.empty()&&ids.size()<12){ids.push_back(personalPending.front());personalPending.pop_front();}lastPersonalRequest=GetTickCount64();}
        nlohmann::json answer;bool online=false;try{string query="query{";for(size_t i=0;i<ids.size();i++)query+="u"+to_string(i)+":userByConnection(id:\""+ids[i]+"\",platform:TWITCH){id emote_sets(entitled:true){id flags}}";query+="}";nlohmann::json payload={{"query",query}};auto bytes=httpsGet(L"7tv.io",L"/v3/gql",payload.dump());answer=nlohmann::json::parse(bytes);online=answer.contains("data")&&answer["data"].is_object();}catch(...){ }
        for(size_t i=0;i<ids.size();i++){auto&id=ids[i];vector<string>sets;size_t count=0;try{wstring profilePath=cache+L"\\personal-"+wide(id)+L".json";nlohmann::json user;if(online){user=answer["data"].value("u"+to_string(i),nlohmann::json{});string value=user.dump();writeAssetFile(profilePath,vector<BYTE>(value.begin(),value.end()));}else{auto bytes=readAssetFile(profilePath);if(!bytes.empty())user=nlohmann::json::parse(bytes);}if(user.is_object()&&user.contains("emote_sets")&&user["emote_sets"].is_array())for(auto&set:user["emote_sets"]){{lock_guard<mutex>l(mu);if(quit)return;}if(sets.size()>=24)break;string setId=set.value("id",string{});if(!emoteIdValid(setId)||!personalSetEligible(set.value("flags",0u)))continue;bool loaded=false;{lock_guard<mutex>l(mu);auto found=personalSetLoaded.find(setId);loaded=found!=personalSetLoaded.end()&&GetTickCount64()-found->second<300000;}if(!loaded){auto data=jsonData("7tv-personal-set-"+setId,L"7tv.io",L"/v3/emote-sets/"+wide(setId));auto entries=parseSevenCatalog(data,true);count+=entries.size();install("7tv-personal-set",setId,move(entries));lock_guard<mutex>l(mu);personalSetLoaded[setId]=GetTickCount64();}else{lock_guard<mutex>l(mu);count+=catalogs["7tv-personal-set|"+setId].size();}sets.push_back(setId);}}catch(const exception&e){note("PERSONAL_SET_UNAVAILABLE author="+id+" "+e.what());}
            {lock_guard<mutex>l(mu);auto found=personalUsers.find(id);if(found!=personalUsers.end()){found->second.sets=move(sets);found->second.checked=GetTickCount64();found->second.loading=false;}}
            note("PERSONAL_EMOTES_RESOLVED author="+id+" count="+to_string(count));
        }
    }}
    void catalogJob(const string&provider,const string&room,const string&id){try{if(provider=="7tv")seven(room,id);else if(provider=="bttv")bttv(room,id);else ffz(room,id);}catch(const exception&e){note("EMOTE_CATALOG_UNAVAILABLE "+provider+" room="+(room.empty()?"global":room)+" "+e.what());}}
    void work(){CoInitializeEx(nullptr,COINIT_MULTITHREADED);for(;;){function<void()>job;{unique_lock<mutex>l(mu);cv.wait(l,[&]{return quit||!jobs.empty();});if(quit)break;job=move(jobs.front());jobs.pop_front();}try{job();}catch(...){}}CoUninitialize();}
public:
    EmoteService(HWND w,wstring directory,bool online=true):cache(move(directory)),window(w){CreateDirectoryW(cache.c_str(),nullptr);if(online){for(int i=0;i<3;i++)workers.emplace_back([this]{work();});globals();}}
    void globals(){for(string provider:{"7tv","bttv","ffz"})queue([this,provider]{catalogJob(provider,"","");});}
    void channel(const string&room,const string&id,bool force=false){if(id.empty()||!all_of(id.begin(),id.end(),[](char c){return c>='0'&&c<='9';}))return;{lock_guard<mutex>l(mu);if(!force&&!channels.insert(room).second)return;}for(string provider:{"7tv","bttv","ffz"})queue([this,provider,room,id]{catalogJob(provider,room,id);});}
    bool lookup(const string&room,const string&code,EmoteSpec&out,const string&author={}){lock_guard<mutex>l(mu);bool found=false;int best=-1;for(string provider:{"ffz","bttv","7tv"})for(string scope:{string{},room}){auto catalog=catalogs.find(provider+"|"+scope);if(catalog==catalogs.end())continue;auto entry=catalog->second.find(code);if(entry==catalog->second.end())continue;auto&spec=entry->second;if(!spec.restriction.empty()&&spec.restriction!=room)continue;int priority=spec.priority+(scope.empty()?0:100);if(priority>best){out=spec;best=priority;found=true;}}if(!author.empty()){auto user=personalUsers.find(author);if(user!=personalUsers.end()){user->second.lastUse=GetTickCount64();for(auto&set:user->second.sets){auto catalog=catalogs.find("7tv-personal-set|"+set);if(catalog==catalogs.end())continue;auto item=catalog->second.find(code);if(item!=catalog->second.end()&&best<80){out=item->second;best=80;found=true;}}}}return found;}
    void personal(const string&id){if(!twitchUserIdValid(id))return;bool start=false;{lock_guard<mutex>l(mu);if(quit||personalPending.size()>=128)return;auto found=personalUsers.find(id);if(found!=personalUsers.end()&&(found->second.loading||(found->second.checked&&GetTickCount64()-found->second.checked<300000)))return;if(found==personalUsers.end()&&personalUsers.size()>=2048){auto victim=personalUsers.end();for(auto it=personalUsers.begin();it!=personalUsers.end();++it)if(!it->second.loading&&(victim==personalUsers.end()||it->second.lastUse<victim->second.lastUse))victim=it;if(victim==personalUsers.end())return;personalUsers.erase(victim);}auto&user=personalUsers[id];user.loading=true;user.lastUse=GetTickCount64();personalPending.push_back(id);if(!personalRunning){personalRunning=true;start=true;}}if(start)queue([this]{personalBatch();});}
    void request(EmoteSpec spec){if(!emoteUrlAllowed(spec.url))return;{lock_guard<mutex>l(mu);auto retry=retryAfter.find(spec.key);if(retry!=retryAfter.end()&&GetTickCount64()<retry->second)return;if(requested.size()>=2048||!requested.insert(spec.key).second)return;retryAfter.erase(spec.key);}queue([this,spec]{try{wstring path=cache+L"\\image-"+to_wstring(hash<string>{}(spec.url))+L".bin";auto bytes=readAssetFile(path);if(bytes.empty()){bytes=fetchEmoteUrl(spec.url);writeAssetFile(path,bytes);}auto animation=decodeAnimation(bytes);{lock_guard<mutex>l(mu);updates.images.push_back({spec,move(animation)});}PostMessageW(window,WM_APP+4,0,0);}catch(const exception&e){{lock_guard<mutex>l(mu);requested.erase(spec.key);retryAfter[spec.key]=GetTickCount64()+60000;}note("EMOTE_IMAGE_UNAVAILABLE "+spec.key+" "+e.what());}},true);}
    EmoteUpdates take(){lock_guard<mutex>l(mu);EmoteUpdates result;swap(result,updates);return result;}
    bool retryDue(){lock_guard<mutex>l(mu);return any_of(retryAfter.begin(),retryAfter.end(),[](auto&entry){return GetTickCount64()>=entry.second;});}
    void refreshPersonals(){lock_guard<mutex>l(mu);for(auto&user:personalUsers)user.second.checked=0;personalSetLoaded.clear();}
#ifdef LUMA_TESTS
    void testCatalog(const string&provider,const string&scope,map<string,EmoteSpec>entries){install(provider,scope,move(entries));}
    void testAuthor(const string&author,vector<string>sets){lock_guard<mutex>l(mu);personalUsers[author].sets=move(sets);personalUsers[author].checked=GetTickCount64();}
#endif
    void retryFailures(){lock_guard<mutex>l(mu);retryAfter.clear();}
    void forget(const string&key){lock_guard<mutex>l(mu);requested.erase(key);}
    ~EmoteService(){{lock_guard<mutex>l(mu);quit=true;jobs.clear();cv.notify_all();}for(auto&t:workers)if(t.joinable())t.join();}
};

class EmoteSpace final:public IDWriteInlineObject {
    LONG refs=1;float width,height;
public:
    EmoteSpace(float w,float h):width(w),height(h){}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void**out)override{if(!out)return E_POINTER;*out=nullptr;if(id==__uuidof(IUnknown)||id==__uuidof(IDWriteInlineObject)){*out=this;AddRef();return S_OK;}return E_NOINTERFACE;}
    ULONG STDMETHODCALLTYPE AddRef()override{return (ULONG)InterlockedIncrement(&refs);}
    ULONG STDMETHODCALLTYPE Release()override{LONG n=InterlockedDecrement(&refs);if(!n)delete this;return (ULONG)n;}
    HRESULT STDMETHODCALLTYPE Draw(void*,IDWriteTextRenderer*,FLOAT,FLOAT,BOOL,BOOL,IUnknown*)override{return S_OK;}
    HRESULT STDMETHODCALLTYPE GetMetrics(DWRITE_INLINE_OBJECT_METRICS*m)override{if(!m)return E_POINTER;*m={width,height,height*.85f,FALSE};return S_OK;}
    HRESULT STDMETHODCALLTYPE GetOverhangMetrics(DWRITE_OVERHANG_METRICS*m)override{if(!m)return E_POINTER;*m={};return S_OK;}
    HRESULT STDMETHODCALLTYPE GetBreakConditions(DWRITE_BREAK_CONDITION*before,DWRITE_BREAK_CONDITION*after)override{*before=DWRITE_BREAK_CONDITION_NEUTRAL;*after=DWRITE_BREAK_CONDITION_NEUTRAL;return S_OK;}
};
struct InlineEmote {UINT position=0;string key;float width=0,height=0;bool overlay=false;UINT anchor=0;unsigned effects=0;float boxWidth=0,boxHeight=0,anchorWidth=0,anchorHeight=0;ULONGLONG born=0;};
struct PreparedMessage {IDWriteTextLayout*layout=nullptr;vector<InlineEmote>emotes;float width=0,font=0;unsigned epoch=0;~PreparedMessage(){if(layout)layout->Release();}};
