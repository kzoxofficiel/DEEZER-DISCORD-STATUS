struct TrackResult {std::string cover,link;};
std::wstring normalized(const std::string& value) {
 std::wstring w=wide(value);
 if(w.empty())return {};
 int n=LCMapStringEx(LOCALE_NAME_INVARIANT,LCMAP_LOWERCASE,w.data(),(int)w.size(),nullptr,0,nullptr,nullptr,0);
 if(n>0){std::wstring lowered(n,0);LCMapStringEx(LOCALE_NAME_INVARIANT,LCMAP_LOWERCASE,w.data(),(int)w.size(),lowered.data(),n,nullptr,nullptr,0);w=lowered;}
 std::vector<WORD> types(w.size());
 if(!GetStringTypeW(CT_CTYPE1,w.data(),(int)w.size(),types.data()))return w;
 std::wstring out;for(size_t i=0;i<w.size();i++)if(types[i]&(C1_ALPHA|C1_DIGIT))out+=w[i];
 return out;
}
double bitmapDistance(HBITMAP a,HBITMAP b) {
 DIBSECTION x{},y{};
 if(!a||!b||!GetObjectW(a,sizeof(x),&x)||!GetObjectW(b,sizeof(y),&y)||
    !x.dsBm.bmBits||!y.dsBm.bmBits||x.dsBm.bmWidth!=80||y.dsBm.bmWidth!=80||
    abs(x.dsBm.bmHeight)!=80||abs(y.dsBm.bmHeight)!=80)return 1000;
 auto p=(const BYTE*)x.dsBm.bmBits;auto q=(const BYTE*)y.dsBm.bmBits;
 double total=0;
 for(int row=0;row<80;row++)for(int col=0;col<80;col++)for(int c=0;c<3;c++)
  total+=abs((int)p[row*x.dsBm.bmWidthBytes+col*4+c]-(int)q[row*y.dsBm.bmWidthBytes+col*4+c]);
 return total/(80*80*3);
}
TrackResult findTrack(const std::string& artist,const std::string& title,const std::string& album,std::vector<BYTE>& thumbnail) {
 struct Candidate {std::string cover,thumbnailUrl,link;bool albumMatch;};
 std::vector<Candidate> candidates;
 auto lead=artist.substr(0,artist.find(",")); auto a=normalized(lead),t=normalized(title),al=normalized(album);
 if(a.empty()||t.empty())return {};
 for(const auto& query:std::vector<std::string>{"artist:\""+lead+"\" track:\""+title+"\"",lead+" "+title}) {
  try {
   auto body=httpGet(L"api.deezer.com","/search?q="+encode(query)+"&limit=10");
   auto results=JsonObject::Parse(wide(body)).GetNamedArray(L"data");
   for(auto item:results) {
    try {
     auto track=item.GetObject();
     auto name=utf(std::wstring(track.GetNamedString(L"title",L"")));
     auto performer=utf(std::wstring(track.GetNamedObject(L"artist").GetNamedString(L"name",L"")));
     if(normalized(name)!=t||normalized(performer)!=a)continue;
     auto record=track.GetNamedObject(L"album");
     auto recordName=utf(std::wstring(record.GetNamedString(L"title",L"")));
     auto cover=utf(std::wstring(record.GetNamedString(L"cover_big",L"")));
     auto thumbnailUrl=utf(std::wstring(record.GetNamedString(L"cover_medium",L"")));
     auto link=utf(std::wstring(track.GetNamedString(L"link",L"")));
     if(link.rfind("https://www.deezer.com/",0)!=0)link.clear();
     if(cover.rfind("https://",0)!=0)cover=thumbnailUrl;
     if(cover.rfind("https://",0)!=0)cover.clear();
     if(thumbnailUrl.rfind("https://",0)!=0)thumbnailUrl=cover;
     if(std::none_of(candidates.begin(),candidates.end(),[&](const Candidate& c){return c.cover==cover&&c.link==link;}))
      candidates.push_back({cover,thumbnailUrl,link,!al.empty()&&normalized(recordName)==al});
    }catch(...){}
   }
  }catch(...){}
  if(!candidates.empty())break;
 }
 if(candidates.empty())return {};
 std::stable_sort(candidates.begin(),candidates.end(),[](const Candidate& x,const Candidate& y){return x.albumMatch>y.albumMatch;});
 TrackResult result{"",candidates.front().link};
 HBITMAP original=decodeBitmap(thumbnail);
 if(original) {
  double best=1000;int attempts=0;
  for(const auto& c:candidates) {
   if(c.thumbnailUrl.empty()||attempts>=4)continue;
   ++attempts;HBITMAP image=previewBitmap(c.thumbnailUrl);
   double distance=bitmapDistance(original,image);
   if(image)DeleteObject(image);
   if(distance<best){best=distance;if(distance<=32){result.cover=c.cover;result.link=c.link;}}
   if(best<8)break;
  }
  DeleteObject(original);
  if(result.cover.empty()&&!al.empty())for(const auto& c:candidates)if(c.albumMatch&&!c.cover.empty()){result={c.cover,c.link};break;}
 } else {
  for(const auto& c:candidates)if(!c.cover.empty()&&(al.empty()||c.albumMatch)){result={c.cover,c.link};break;}
 }
 return result;
}



