#pragma once
#include <winrt/Windows.Web.Http.h>
#include <winrt/Windows.Web.Http.Headers.h>
#include <winrt/Windows.Security.Cryptography.h>
#include <winrt/Windows.Security.Cryptography.Core.h>
#include <winrt/Windows.Storage.Streams.h>

constexpr int updateId=161;
HWND updateButton;
bool autoUpdate;
constexpr UINT updateResult=WM_APP+91;
constexpr wchar_t version[]=L"1.0.0";
constexpr wchar_t api[]=L"https://api.github.com/repositories/1517823340/releases/latest";

bool newer(const wstring& tag) {
    unsigned a,b,c,x,y,z;
    wchar_t extra;
    swscanf_s(version,L"%u.%u.%u",&x,&y,&z);
    return swscanf_s(tag.c_str(),L"v%u.%u.%u%c",&a,&b,&c,&extra,1u)==3
        && tag==L"v"+to_wstring(a)+L"."+to_wstring(b)+L"."+to_wstring(c)
        && tie(a,b,c)>tie(x,y,z);
}

// Windows keeps the running image mapped after a rename. Never restart
// in the middle of dictation. Restore the previous name if promotion fails.
void checkUpdates() {
    static atomic_bool checking=false;
    if(!autoUpdate || checking.exchange(true)) return;
    thread([] {
        using namespace winrt::Windows;
        using namespace Security::Cryptography;
        int resultCode=0;
        try {
            winrt::init_apartment();
            Web::Http::HttpClient client;
            client.DefaultRequestHeaders().UserAgent().ParseAdd(L"JustMoan/1.0");
            auto release=Data::Json::JsonObject::Parse(client.GetStringAsync(Foundation::Uri(api)).get());
            wstring tag(release.GetNamedString(L"tag_name"));
            if(newer(tag)) {
                resultCode=2;
                for(auto asset:release.GetNamedArray(L"assets")) {
                    auto file=asset.GetObject();
                    if(file.GetNamedString(L"name")!=L"JustMoan.exe") continue;
                    wstring url=L"https://github.com/built-by-dhruv/JustMoan/releases/download/"+tag+L"/JustMoan.exe";
                    if(file.GetNamedString(L"browser_download_url")!=url || file.GetNamedNumber(L"size")>64000000) break;
                    auto data=client.GetBufferAsync(Foundation::Uri(url)).get();
                    auto hash=Core::HashAlgorithmProvider::OpenAlgorithm(L"SHA256").HashData(data);
                    wstring digest=L"sha256:"+wstring(CryptographicBuffer::EncodeToHexString(hash));
                    if(_wcsicmp(digest.c_str(),file.GetNamedString(L"digest").c_str())) break;
                    if(readSetting(L"AutoUpdate")!=L"1") break;
                    wchar_t path[32768];
                    GetModuleFileName(nullptr,path,32768);
                    wstring old=wstring(path)+L".previous", next=wstring(path)+L".new";
                    ofstream out(next,ios::binary);
                    out.write(reinterpret_cast<const char*>(data.data()),data.Length());
                    out.close();
                    if(!out || !MoveFileEx(path,old.c_str(),MOVEFILE_REPLACE_EXISTING)) break;
                    if(!MoveFile(next.c_str(),path)) {
                        MoveFile(old.c_str(),path);
                        break;
                    }
                    resultCode=1;
                    break;
                }
            }
        } catch(...) {resultCode=2;}
        PostMessage(panel,updateResult,resultCode,0);
        checking=false;
    }).detach();
}
