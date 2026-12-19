#pragma once
// Inter 4.1 is embedded and loaded privately. No Windows font installation.
class AppFontEnumerator final:public IDWriteFontFileEnumerator {
    LONG refs=1;IDWriteFactory*factory;vector<wstring>files;size_t next=0;IDWriteFontFile*current=nullptr;
public:
    AppFontEnumerator(IDWriteFactory*f,vector<wstring>paths):factory(f),files(move(paths)){factory->AddRef();}
    ~AppFontEnumerator(){if(current)current->Release();factory->Release();}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void**out)override{if(!out)return E_POINTER;*out=nullptr;if(id==__uuidof(IUnknown)||id==__uuidof(IDWriteFontFileEnumerator)){*out=this;AddRef();return S_OK;}return E_NOINTERFACE;}
    ULONG STDMETHODCALLTYPE AddRef()override{return (ULONG)InterlockedIncrement(&refs);}
    ULONG STDMETHODCALLTYPE Release()override{LONG n=InterlockedDecrement(&refs);if(!n)delete this;return (ULONG)n;}
    HRESULT STDMETHODCALLTYPE MoveNext(BOOL*available)override{if(!available)return E_POINTER;*available=FALSE;if(current){current->Release();current=nullptr;}if(next>=files.size())return S_OK;HRESULT hr=factory->CreateFontFileReference(files[next++].c_str(),nullptr,&current);if(SUCCEEDED(hr))*available=TRUE;return hr;}
    HRESULT STDMETHODCALLTYPE GetCurrentFontFile(IDWriteFontFile**file)override{if(!file)return E_POINTER;*file=current;if(!current)return E_FAIL;current->AddRef();return S_OK;}
};
class AppFontLoader final:public IDWriteFontCollectionLoader {
    LONG refs=1;vector<wstring>paths;
public:
    explicit AppFontLoader(vector<wstring>files):paths(move(files)){}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void**out)override{if(!out)return E_POINTER;*out=nullptr;if(id==__uuidof(IUnknown)||id==__uuidof(IDWriteFontCollectionLoader)){*out=this;AddRef();return S_OK;}return E_NOINTERFACE;}
    ULONG STDMETHODCALLTYPE AddRef()override{return (ULONG)InterlockedIncrement(&refs);}
    ULONG STDMETHODCALLTYPE Release()override{LONG n=InterlockedDecrement(&refs);if(!n)delete this;return (ULONG)n;}
    HRESULT STDMETHODCALLTYPE CreateEnumeratorFromKey(IDWriteFactory*factory,const void*,UINT32,IDWriteFontFileEnumerator**out)override{if(!out)return E_POINTER;*out=new AppFontEnumerator(factory,paths);return S_OK;}
};
static IDWriteFontCollection*appFontCollection=nullptr;
static AppFontLoader*appFontLoader=nullptr;
static vector<wstring>appFontFiles;
static const wchar_t*appFontFamily(){return appFontCollection?L"Inter":L"Segoe UI";}
static bool initializeAppFonts(IDWriteFactory*factory,wstring directory,HINSTANCE instance=nullptr){
    wchar_t absolute[32768];DWORD length=GetFullPathNameW(directory.c_str(),32768,absolute,nullptr);if(!length||length>=32768)return false;directory=absolute;
    CreateDirectoryW(directory.c_str(),nullptr);vector<wstring>files;
    const wchar_t*names[]={L"Inter-Regular.ttf",L"Inter-SemiBold.ttf"};
    for(int i=0;i<2;i++){wstring path=directory+L"\\"+names[i];if(instance){HRSRC resource=FindResourceW(instance,MAKEINTRESOURCEW(201+i),RT_RCDATA);if(!resource)return false;auto data=LoadResource(instance,resource);auto*bytes=(const BYTE*)LockResource(data);DWORD size=SizeofResource(instance,resource);if(!bytes||!size)return false;auto existing=readAssetFile(path);if(existing.size()!=size||memcmp(existing.data(),bytes,size)!=0){writeAssetFile(path,vector<BYTE>(bytes,bytes+size));existing=readAssetFile(path);if(existing.size()!=size||memcmp(existing.data(),bytes,size)!=0)return false;}}if(GetFileAttributesW(path.c_str())==INVALID_FILE_ATTRIBUTES)return false;files.push_back(path);}
    auto*loader=new AppFontLoader(files);if(FAILED(factory->RegisterFontCollectionLoader(loader))){loader->Release();return false;}DWORD key=1;IDWriteFontCollection*collection=nullptr;HRESULT hr=factory->CreateCustomFontCollection(loader,&key,sizeof(key),&collection);UINT index=0;BOOL exists=FALSE;if(SUCCEEDED(hr))hr=collection->FindFamilyName(L"Inter",&index,&exists);
    if(FAILED(hr)||!exists){if(collection)collection->Release();factory->UnregisterFontCollectionLoader(loader);loader->Release();return false;}
    appFontLoader=loader;appFontCollection=collection;appFontFiles=files;for(auto&file:files)AddFontResourceExW(file.c_str(),FR_PRIVATE,nullptr);return true;
}
static void releaseAppFonts(IDWriteFactory*factory){if(appFontCollection){appFontCollection->Release();appFontCollection=nullptr;}if(appFontLoader){factory->UnregisterFontCollectionLoader(appFontLoader);appFontLoader->Release();appFontLoader=nullptr;}for(auto&file:appFontFiles)RemoveFontResourceExW(file.c_str(),FR_PRIVATE,nullptr);appFontFiles.clear();}
