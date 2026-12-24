#include <windows.h>
#include <shellapi.h>
#include <winhttp.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Media.Control.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Windows.Data.Json.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <map>
#include <string>
#include <thread>
#include <vector>
#include <mutex>
#include <ctime>
#include <sstream>
#pragma comment(lib,"windowsapp.lib")
#pragma comment(lib,"winhttp.lib")
#pragma comment(lib,"shell32.lib")
using namespace winrt;
using namespace Windows::Media::Control;
using namespace Windows::Data::Json;
using namespace Windows::Storage::Streams;
using namespace std::chrono_literals;
static const std::string client="1512467085094027465";
static const std::string logo="https://cdn-images.dzcdn.net/images/misc/12c8617cbd265ce4e8a63d38861a53fc/500x500-000000-80-0-0.jpg";
std::wstring wide(const std::string& s) {
 if(s.empty()) return {}; int n=MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),nullptr,0);
 std::wstring w(n,0); MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),w.data(),n); return w;
}
std::string utf(const std::wstring& s) {
 if(s.empty()) return {}; int n=WideCharToMultiByte(CP_UTF8,0,s.data(),(int)s.size(),nullptr,0,nullptr,nullptr);
 std::string r(n,0); WideCharToMultiByte(CP_UTF8,0,s.data(),(int)s.size(),r.data(),n,nullptr,nullptr); return r;
}
std::string quote(const std::string& s) { return utf(std::wstring(JsonValue::CreateStringValue(wide(s)).Stringify())); }
std::wstring lower(std::wstring s) { for(auto& c:s) c=(wchar_t)towlower(c); return s; }
std::string encode(const std::string& s) {
 const char* hex="0123456789ABCDEF"; std::string r;
 for(unsigned char c:s) { if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'||c=='~') r+=c;
 else {r+='%';r+=hex[c>>4];r+=hex[c&15];} } return r;
}
struct HttpHandle { HINTERNET h=nullptr; ~HttpHandle(){if(h) WinHttpCloseHandle(h);} };
#include "cover_preview.h"
std::string httpGet(const wchar_t* host,const std::string& path) {
 HttpHandle session{WinHttpOpen(L"DeezerStatus/1.0",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0)};
 if(!session.h)return {};
 WinHttpSetTimeouts(session.h,5000,5000,8000,8000);
 HttpHandle conn{WinHttpConnect(session.h,host,INTERNET_DEFAULT_HTTPS_PORT,0)};if(!conn.h)return {};
 auto wpath=wide(path);
 HttpHandle req{WinHttpOpenRequest(conn.h,L"GET",wpath.c_str(),nullptr,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE)};
 if(!req.h||!WinHttpSendRequest(req.h,WINHTTP_NO_ADDITIONAL_HEADERS,0,WINHTTP_NO_REQUEST_DATA,0,0,0)||!WinHttpReceiveResponse(req.h,nullptr))return {};
 DWORD code=0,size=sizeof(code);
 if(!WinHttpQueryHeaders(req.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,WINHTTP_HEADER_NAME_BY_INDEX,&code,&size,WINHTTP_NO_HEADER_INDEX)||code!=200)return {};
 std::string body;DWORD available=0,read=0;
 while(WinHttpQueryDataAvailable(req.h,&available)&&available) {
  if(body.size()+available>2000000)return {};
  std::vector<char> buf(available);if(!WinHttpReadData(req.h,buf.data(),available,&read)||!read)break;body.append(buf.data(),read);
 }
 return body;
}
#include "track_lookup.h"
class Discord {
 HANDLE pipe=INVALID_HANDLE_VALUE;
 bool writeAll(const void* ptr,DWORD n) {auto p=(const char*)ptr; while(n){DWORD k=0;if(!WriteFile(pipe,p,n,&k,nullptr)||!k)return false;p+=k;n-=k;}return true;}
 bool readAll(void* ptr,DWORD n) {auto p=(char*)ptr; while(n){DWORD k=0;if(!ReadFile(pipe,p,n,&k,nullptr)||!k)return false;p+=k;n-=k;}return true;}
 public:
 ~Discord(){close();}
 void close(){if(pipe!=INVALID_HANDLE_VALUE){CloseHandle(pipe);pipe=INVALID_HANDLE_VALUE;}}
 bool packet(uint32_t op,const std::string& data) {uint32_t h[2]={op,(uint32_t)data.size()};return writeAll(h,8)&&writeAll(data.data(),h[1]);}
 bool alive() const {return pipe!=INVALID_HANDLE_VALUE && PeekNamedPipe(pipe,nullptr,0,nullptr,nullptr,nullptr)!=FALSE;}
 bool response(bool handshake,const std::string& expected={}) {
  for(int i=0;i<32;i++) {
   uint32_t h[2];if(!readAll(h,8)||h[1]>1048576)return false;
   std::string b(h[1],0);if(h[1]&&!readAll(b.data(),h[1]))return false;
   if(h[0]==3){if(!packet(4,b))return false;continue;}
   if(h[0]==2)return false;
   try {
    auto j=JsonObject::Parse(wide(b));
    std::wstring evt; if(j.HasKey(L"evt")){auto v=j.GetNamedValue(L"evt");if(v.ValueType()==JsonValueType::String)evt=std::wstring(v.GetString());}
    if(handshake){if(evt==L"READY")return true;if(evt==L"ERROR")return false;continue;}
    if(!j.HasKey(L"nonce"))continue; auto n=j.GetNamedValue(L"nonce");if(n.ValueType()!=JsonValueType::String||n.GetString()!=wide(expected))continue;
    return evt!=L"ERROR";
   }catch(...){return false;}
  }
  return false;
 }
 bool connect() {close(); for(int i=0;i<10;i++){auto path=L"\\\\.\\pipe\\discord-ipc-"+std::to_wstring(i);
 pipe=CreateFileW(path.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING,0,nullptr);
 if(pipe!=INVALID_HANDLE_VALUE){if(packet(0,"{\"v\":1,\"client_id\":"+quote(client)+"}")&&response(true))return true;close();} }return false;}
 bool activity(const std::string& a,const std::string& t,const std::string& album,const std::string& cover,long long start,bool clear=false,const std::string& link={},long long end=0) {
 if(pipe==INVALID_HANDLE_VALUE&&!connect())return false;
 static unsigned nonce=0; std::string activity="null";
 if(!clear) {std::string state=a+(album.empty()?"":" • "+album);
 // Discord permits up to 128 characters per text field.
 auto shorten=[](std::string x){auto w=wide(x);if(w.size()>128)w.resize(128);return utf(w);};
 std::string stamps="\"timestamps\":{\"start\":"+std::to_string(start);if(end>start)stamps+=",\"end\":"+std::to_string(end);stamps+="}";
 std::string assets="\"assets\":{\"large_image\":"+quote(cover.empty()?logo:cover);if(!album.empty())assets+=",\"large_text\":"+quote(shorten(album));assets+="}";
 activity="{\"type\":2,\"details\":"+quote(shorten(t))+",\"state\":"+quote(shorten(state))+","+stamps+","+assets+",\"buttons\":[{\"label\":\"Écouter sur Deezer\",\"url\":"+quote(link)+"}]}";
 }
 auto requestId=std::to_string(++nonce);
 auto msg="{\"cmd\":\"SET_ACTIVITY\",\"args\":{\"pid\":"+std::to_string(GetCurrentProcessId())+",\"activity\":"+activity+"},\"nonce\":"+quote(requestId)+"}";
 if(packet(1,msg)&&response(false,requestId))return true;close();return false;
 }
};
struct Song {std::string artist,title,album; std::vector<BYTE> thumbnail; long long position=0,duration=0;};
Song media(const std::string& previous) {
 try {auto mgr=GlobalSystemMediaTransportControlsSessionManager::RequestAsync().get();
 auto sessions=mgr.GetSessions();
 for(auto const& s:sessions) {
  if(lower(std::wstring(s.SourceAppUserModelId())).find(L"deezer")==std::wstring::npos)continue;
  if(s.GetPlaybackInfo().PlaybackStatus()!=GlobalSystemMediaTransportControlsSessionPlaybackStatus::Playing)continue;
  auto p=s.TryGetMediaPropertiesAsync().get();
  Song song{utf(std::wstring(p.Artist())),utf(std::wstring(p.Title())),utf(std::wstring(p.AlbumTitle()))};
    if(!song.artist.empty()&&!song.title.empty()) {
   try {auto timeline=s.GetTimelineProperties();song.position=timeline.Position().count()/10000000; song.duration=(timeline.EndTime()-timeline.StartTime()).count()/10000000;}catch(...){}
   if(song.artist+"\n"+song.title+"\n"+song.album!=previous) {
    try {
     auto ref=p.Thumbnail();
     if(ref) {
      auto stream=ref.OpenReadAsync().get();
      auto length=stream.Size();
      if(length>0&&length<=8000000) {
       DataReader reader(stream.GetInputStreamAt(0));
       auto count=reader.LoadAsync((uint32_t)length).get();
       song.thumbnail.resize(count);reader.ReadBytes(song.thumbnail);reader.Close();
      }
     }
    }catch(...){}
   }
   return song;
  }
 }
 }catch(...){} return {};
}
std::atomic<bool> enabled=false, stopping=false;
std::mutex guard;
std::wstring status=L"Status désactivé",display=L"Rien en écoute",timeDisplay;
HWND windowHandle=nullptr, titleLabel=nullptr,statusLabel=nullptr,toggleButton=nullptr, coverLabel=nullptr; HBITMAP pendingBitmap=nullptr, shownBitmap=nullptr;
void setStatus(std::wstring s,std::wstring d) {std::lock_guard<std::mutex> l(guard);status=s;display=d;if(windowHandle)PostMessageW(windowHandle,WM_APP+1,0,0);}
void worker() {
 init_apartment(apartment_type::multi_threaded);
 Discord discord; std::string last,observed,cover,link; std::map<std::string,std::pair<std::string,std::string>> cache; std::vector<BYTE> observedThumbnail; long long started=0,updated=0,lastLookup=0,lastSentPosition=-1;bool active=false;
 while(!stopping) {
  if(!enabled) {if(active){discord.activity("","","","",0,true);active=false;}last.clear();observed.clear();lastSentPosition=-1;setStatus(L"Status désactivé",L"Rien en écoute");}
  else {
   Song s=media(observed);std::string id=s.artist+"\n"+s.title+"\n"+s.album;
   if(s.title.empty()) {if(active){discord.activity("","","","",0,true);active=false;}last.clear();observed.clear();lastSentPosition=-1;setStatus(L"En attente de Deezer",L"Rien en écoute");}
   else {
    auto now=(long long)time(nullptr);
    if(id!=observed) {
     observedThumbnail=s.thumbnail;lastLookup=now;started=now;auto found=cache.find(id); if(found!=cache.end()){cover=found->second.first;link=found->second.second;}else{link.clear();auto match=findTrack(s.artist,s.title,s.album,s.thumbnail);cover=match.cover;link=match.link;if(link.empty())link="https://www.deezer.com/search/"+encode(s.artist+" "+s.title);if(!cover.empty()){if(cache.size()>=100)cache.clear();cache[id]={cover,link};}}
     HBITMAP image=decodeBitmap(s.thumbnail); if(!image&&!cover.empty())image=previewBitmap(cover);
     {std::lock_guard<std::mutex> l(guard);if(pendingBitmap)DeleteObject(pendingBitmap);pendingBitmap=image;}
     if(windowHandle)PostMessageW(windowHandle,WM_APP+3,0,0);observed=id;
    }
    if(cover.empty() && now-lastLookup>=90) {
     lastLookup=now;auto match=findTrack(s.artist,s.title,s.album,observedThumbnail);
     if(!match.cover.empty()){cover=match.cover;if(!match.link.empty())link=match.link;
      if(cache.size()>=100)cache.clear();cache[id]={cover,link};last.clear();
     }
    }
    if(active&&!discord.alive()){discord.close();active=false;last.clear();}
    long long pos=(s.position<0?0LL:s.position),duration=(s.duration<0?0LL:s.duration);
    if(id!=last||!active||now-updated>=15||std::llabs(pos-lastSentPosition)>=5) {
      long long startTime=now-pos;long long endTime=duration>0?startTime+duration:0;
      active=discord.activity(s.artist,s.title,s.album,cover,startTime,false,link,endTime);
      if(active){last=id;updated=now;lastSentPosition=pos;}
    }
    setStatus(active?L"En écoute sur Discord":L"Discord indisponible — nouvel essai",wide(s.title+"\npar "+s.artist+(s.album.empty()?"":" • "+s.album)));
    auto formatTime=[](long long n){return std::to_wstring(n/60)+L":"+ (n%60<10?L"0":L"")+std::to_wstring(n%60);};
    {std::lock_guard<std::mutex> l(guard);timeDisplay=formatTime(pos)+(duration>0?L" / "+formatTime(duration):L"");}
   }
  }
  for(int i=0;i<20&&!stopping;i++)std::this_thread::sleep_for(100ms);
 }
 if(active)discord.activity("","","","",0,true);
 discord.close(); uninit_apartment();
}
void toggle();
#include "ui.h"
#include "desktop.h"











