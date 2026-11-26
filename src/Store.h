#pragma once
#include <windows.h>
#include <string>
#include <vector>
struct Entry { std::wstring keyword, description, category, tags; };
static std::wstring config;
static std::wstring encode(const std::wstring& s) {
    std::wstring r=L"v:";
    for(wchar_t c:s) { switch(c) {case L'\\':r+=L"\\\\";break;case L' ':r+=L"\\s";break;case L'\t':r+=L"\\t";break;case L'\r':r+=L"\\r";break;case L'\n':r+=L"\\n";break;default:r+=c;} } return r;
}
static bool decode(const std::wstring& s,std::wstring& r) {
    if(s.substr(0,2)!=L"v:") return false;
    r.clear(); for(size_t i=2;i<s.size();i++) { wchar_t c=s[i]; if(c==L'\\') {if(++i==s.size()) return false; switch(s[i]) {case L'\\':c=L'\\';break;case L's':c=L' ';break;case L't':c=L'\t';break;case L'r':c=L'\r';break;case L'n':c=L'\n';break;default:return false;}} r+=c;} return true;
}
static std::wstring read(const std::wstring& path,const wchar_t* section,const wchar_t* key) { std::vector<wchar_t> b(32768); GetPrivateProfileStringW(section,key,L"",b.data(),(DWORD)b.size(),path.c_str()); return b.data(); }
static bool load(const std::wstring& path,std::vector<Entry>& out) {
    auto version=read(path,L"SearchShelf",L"version");
    if(version!=L"1" && version!=L"2") return false;
    auto count=read(path,L"SearchShelf",L"count"); wchar_t* end=nullptr; long n=wcstol(count.c_str(),&end,10);
    if(count.empty() || *end || n<0 || n>1000) return false;
    std::vector<Entry> result;
    for(int i=0;i<n;i++) { auto section=L"Item"+std::to_wstring(i); Entry e; if(!decode(read(path,section.c_str(),L"keyword"),e.keyword) || !decode(read(path,section.c_str(),L"description"),e.description) || e.keyword.empty() || e.keyword.size()>4096 || e.description.size()>512) return false;
        if(version==L"2" && (!decode(read(path,section.c_str(),L"category"),e.category) || !decode(read(path,section.c_str(),L"tags"),e.tags) || e.category.size()>128 || e.tags.size()>512)) return false;
        result.push_back(e); }
    out=std::move(result); return true;
}
static bool save(const std::wstring& path,const std::vector<Entry>& data) {
    auto tmp=path+L".tmp";
    HANDLE f=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE) return false;
    WORD bom=0xfeff; DWORD wrote; bool ok=WriteFile(f,&bom,2,&wrote,nullptr)!=0; CloseHandle(f);
    auto put=[&](const wchar_t* section,const wchar_t* key,const std::wstring& value) { if(!WritePrivateProfileStringW(section,key,value.c_str(),tmp.c_str())) ok=false; };
    put(L"SearchShelf",L"version",L"2"); put(L"SearchShelf",L"count",std::to_wstring(data.size()));
    for(size_t i=0;i<data.size();i++) { auto section=L"Item"+std::to_wstring(i); put(section.c_str(),L"keyword",encode(data[i].keyword)); put(section.c_str(),L"description",encode(data[i].description)); put(section.c_str(),L"category",encode(data[i].category)); put(section.c_str(),L"tags",encode(data[i].tags)); }
    WritePrivateProfileStringW(nullptr,nullptr,nullptr,tmp.c_str());
    if(ok && path==config && read(path,L"SearchShelf",L"version")==L"1" && GetFileAttributesW((path+L".v1.bak").c_str())==INVALID_FILE_ATTRIBUTES) ok=CopyFileW(path.c_str(),(path+L".v1.bak").c_str(),TRUE)!=FALSE;
    if(ok) ok=MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
    if(!ok) DeleteFileW(tmp.c_str()); return ok;
}
