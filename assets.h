#pragma once
#include <wincodec.h>
#include <condition_variable>
#include <set>
#include <stdexcept>
#include "json.hpp"
#pragma comment(lib,"windowscodecs.lib")

// Metadata is public; no account token or user credentials are sent.
// GraphQL is not a supported third-party API: keep the last successful catalog.
static vector<BYTE> httpsGet(const wstring&host,const wstring&path,const string&body={}) {
    Internet session(WinHttpOpen(L"LumaChat/2.4",WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,0,0,0));
    if(!session)throw runtime_error("HTTP session");
    WinHttpSetTimeouts(session,4000,4000,4000,6000);
    Internet conn(WinHttpConnect(session,host.c_str(),443,0));
    if(!conn)throw runtime_error("HTTP connection");
    Internet req(WinHttpOpenRequest(conn,body.empty()?L"GET":L"POST",path.c_str(),0,0,0,WINHTTP_FLAG_SECURE));
    if(!req)throw runtime_error("HTTP request");
    wstring headers=body.empty()?L"":L"Content-Type: application/json\r\n";if(!body.empty()&&host==L"gql.twitch.tv")headers+=L"Client-ID: kimne78kx3ncx6brgo4mv6wki5h1ko\r\n";
    if(!WinHttpSendRequest(req,headers.c_str(),(DWORD)headers.size(),body.empty()?nullptr:(void*)body.data(),(DWORD)body.size(),(DWORD)body.size(),0)||!WinHttpReceiveResponse(req,0))throw runtime_error("HTTP transport");
    DWORD code=0,len=sizeof(code);
    if(!WinHttpQueryHeaders(req,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,0,&code,&len,0)||code!=200)throw runtime_error("HTTP status");
    vector<BYTE> result;BYTE buf[8192];DWORD read=0;
    do {if(!WinHttpReadData(req,buf,sizeof(buf),&read))throw runtime_error("HTTP body");if(result.size()+read>12*1024*1024)throw runtime_error("HTTP size limit");result.insert(result.end(),buf,buf+read);}while(read);
    return result;
}
static vector<BYTE> readAssetFile(const wstring&path) {
    ifstream f(path,ios::binary|ios::ate);if(!f)return {};
    auto size=f.tellg();if(size<=0||size>12*1024*1024)return {};
    vector<BYTE> data((size_t)size);f.seekg(0);f.read((char*)data.data(),size);return f?data:vector<BYTE>{};
}
static void writeAssetFile(const wstring&path,const vector<BYTE>&data){ofstream f(path,ios::binary|ios::trunc);if(f)f.write((const char*)data.data(),(streamsize)data.size());}

class BadgeService {
    mutex mu;condition_variable cv;bool quit=false;deque<pair<string,string>>jobs;
    set<string> requested,knownRooms;map<string,string> urls;
    vector<pair<string,vector<BYTE>>> ready;wstring cache;HWND window;thread worker;
    void catalog(const string&room){
        wstring path=cache+L"\\catalog-"+wide(room)+L".json";
        vector<BYTE> data;
        try {nlohmann::json query={{"query","query{badges{setID version imageURL(size:DOUBLE)} user(login:\""+room+"\"){broadcastBadges{setID version imageURL(size:DOUBLE)}}}"}};
            data=httpsGet(L"gql.twitch.tv",L"/gql",query.dump());
            auto j=nlohmann::json::parse(data);if(!j.contains("data")||!j["data"].contains("badges"))throw runtime_error("Badge metadata unavailable");
            writeAssetFile(path,data);
        } catch(...){data=readAssetFile(path);}
        if(data.empty())return;
        auto j=nlohmann::json::parse(data,nullptr,false);if(j.is_discarded()||!j.contains("data"))return;
        auto accept=[&](const nlohmann::json&list){if(!list.is_array())return;for(auto&item:list){if(!item.is_object())continue;auto set=item.value("setID",string{}),version=item.value("version",string{}),url=item.value("imageURL",string{});if(set.size()>100||version.size()>40||url.rfind("https://static-cdn.jtvnw.net/badges/v1/",0)!=0)continue;urls[room+"|"+set+"/"+version]=url;}};
        auto&d=j["data"];if(d.contains("badges"))accept(d["badges"]);if(d.contains("user")&&d["user"].is_object()&&d["user"].contains("broadcastBadges"))accept(d["user"]["broadcastBadges"]);
    }
    void run(){for(;;){pair<string,string>job;{unique_lock<mutex>l(mu);cv.wait(l,[&]{return quit||!jobs.empty();});if(quit)return;job=move(jobs.front());jobs.pop_front();}
        try{if(job.first=="catalog"){catalog(job.second);continue;}
            string id=job.first+"|"+job.second;auto it=urls.find(id);if(it==urls.end())continue;
            string url=it->second;size_t prefix=string("https://static-cdn.jtvnw.net").size();
            wstring path=cache+L"\\badge-"+to_wstring(hash<string>{}(url))+L".png";
            auto bytes=readAssetFile(path);if(bytes.empty()){bytes=httpsGet(L"static-cdn.jtvnw.net",wide(url.substr(prefix)));writeAssetFile(path,bytes);}
            {lock_guard<mutex>l(mu);ready.emplace_back(id,move(bytes));}PostMessageW(window,WM_APP+3,0,0);
        }catch(...){/* Failed images stay absent instead of becoming fake badges. */}
    }}
public:
    BadgeService(HWND w,wstring directory):cache(move(directory)),window(w){CreateDirectoryW(cache.c_str(),0);worker=thread([this]{run();});}
    void load(const string&room){lock_guard<mutex>l(mu);if(knownRooms.insert(room).second){jobs.emplace_back("catalog",room);cv.notify_one();}}
    void request(const string&room,const string&key){lock_guard<mutex>l(mu);string id=room+"|"+key;if(requested.size()<4096&&requested.insert(id).second){jobs.emplace_back(room,key);cv.notify_one();}}
    vector<pair<string,vector<BYTE>>> take(){lock_guard<mutex>l(mu);vector<pair<string,vector<BYTE>>>r;r.swap(ready);return r;}
    ~BadgeService(){{lock_guard<mutex>l(mu);quit=true;cv.notify_one();}if(worker.joinable())worker.join();}
};

// DirectWrite reserves the actual image width, including during line wrapping.
class BadgeSpace final:public IDWriteInlineObject {
    LONG refs=1;float size;
public:
    explicit BadgeSpace(float s):size(s){}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void**out)override{if(!out)return E_POINTER;*out=nullptr;if(id==__uuidof(IUnknown)||id==__uuidof(IDWriteInlineObject)){*out=this;AddRef();return S_OK;}return E_NOINTERFACE;}
    ULONG STDMETHODCALLTYPE AddRef()override{return (ULONG)InterlockedIncrement(&refs);}
    ULONG STDMETHODCALLTYPE Release()override{LONG n=InterlockedDecrement(&refs);if(!n)delete this;return (ULONG)n;}
    HRESULT STDMETHODCALLTYPE Draw(void*,IDWriteTextRenderer*,FLOAT,FLOAT,BOOL,BOOL,IUnknown*)override{return S_OK;}
    HRESULT STDMETHODCALLTYPE GetMetrics(DWRITE_INLINE_OBJECT_METRICS*m)override{if(!m)return E_POINTER;*m={size+3,size,size*.83f,FALSE};return S_OK;}
    HRESULT STDMETHODCALLTYPE GetOverhangMetrics(DWRITE_OVERHANG_METRICS*m)override{if(!m)return E_POINTER;*m={};return S_OK;}
    HRESULT STDMETHODCALLTYPE GetBreakConditions(DWRITE_BREAK_CONDITION*before,DWRITE_BREAK_CONDITION*after)override{*before=DWRITE_BREAK_CONDITION_MAY_NOT_BREAK;*after=DWRITE_BREAK_CONDITION_MAY_NOT_BREAK;return S_OK;}
};
