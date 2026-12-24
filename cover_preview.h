#include <wincodec.h>
#include <wrl/client.h>
#pragma comment(lib,"windowscodecs.lib")
#pragma comment(lib,"ole32.lib")
using Microsoft::WRL::ComPtr;
HBITMAP decodeBitmap(std::vector<BYTE>& bytes) {
 try { if(bytes.empty())return nullptr;
  ComPtr<IWICImagingFactory> factory;
  if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory))))return nullptr;
  ComPtr<IWICStream> stream;
  if(FAILED(factory->CreateStream(&stream))||FAILED(stream->InitializeFromMemory(bytes.data(),(DWORD)bytes.size())))return nullptr;
  ComPtr<IWICBitmapDecoder> decoder;
  if(FAILED(factory->CreateDecoderFromStream(stream.Get(),nullptr,WICDecodeMetadataCacheOnLoad,&decoder)))return nullptr;
  ComPtr<IWICBitmapFrameDecode> frame;
  if(FAILED(decoder->GetFrame(0,&frame)))return nullptr;
  ComPtr<IWICBitmapScaler> scaler;
  if(FAILED(factory->CreateBitmapScaler(&scaler))||FAILED(scaler->Initialize(frame.Get(),80,80,WICBitmapInterpolationModeFant)))return nullptr;
  ComPtr<IWICFormatConverter> converter;
  if(FAILED(factory->CreateFormatConverter(&converter))||FAILED(converter->Initialize(scaler.Get(),GUID_WICPixelFormat32bppPBGRA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom)))return nullptr;
  BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=80;bi.bmiHeader.biHeight=-80;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
  void* pixels=nullptr;HBITMAP bitmap=CreateDIBSection(nullptr,&bi,DIB_RGB_COLORS,&pixels,nullptr,0);
  if(!bitmap)return nullptr;
  if(FAILED(converter->CopyPixels(nullptr,320,25600,(BYTE*)pixels))){DeleteObject(bitmap);return nullptr;}
  return bitmap;
 }catch(...){return nullptr;}
}
HBITMAP previewBitmap(const std::string& url) {
 try {
  auto u=wide(url);
  URL_COMPONENTS parts{}; parts.dwStructSize=sizeof(parts);
  parts.dwHostNameLength=(DWORD)-1;parts.dwUrlPathLength=(DWORD)-1;parts.dwExtraInfoLength=(DWORD)-1;
  if(!WinHttpCrackUrl(u.c_str(),0,0,&parts)||parts.nScheme!=INTERNET_SCHEME_HTTPS)return nullptr;
  std::wstring host(parts.lpszHostName,parts.dwHostNameLength);
  std::wstring path(parts.lpszUrlPath,parts.dwUrlPathLength);
  if(parts.dwExtraInfoLength)path.append(parts.lpszExtraInfo,parts.dwExtraInfoLength);
  HttpHandle session{WinHttpOpen(L"DeezerStatus/1.0",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0)};
  if(!session.h)return nullptr;
  WinHttpSetTimeouts(session.h,5000,5000,8000,8000);
  HttpHandle conn{WinHttpConnect(session.h,host.c_str(),parts.nPort,0)};
  if(!conn.h)return nullptr;
  HttpHandle req{WinHttpOpenRequest(conn.h,L"GET",path.c_str(),nullptr,WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE)};
  if(!req.h||!WinHttpSendRequest(req.h,WINHTTP_NO_ADDITIONAL_HEADERS,0,WINHTTP_NO_REQUEST_DATA,0,0,0)||!WinHttpReceiveResponse(req.h,nullptr))return nullptr;
  std::vector<BYTE> bytes;DWORD available=0,n=0;
  while(WinHttpQueryDataAvailable(req.h,&available)&&available) {
   if(bytes.size()+available>8000000)return nullptr;
   size_t offset=bytes.size();bytes.resize(offset+available);
   if(!WinHttpReadData(req.h,bytes.data()+offset,available,&n)||!n)break;
   bytes.resize(offset+n);
  }
  if(bytes.empty())return nullptr;
  return decodeBitmap(bytes);
 }catch(...){return nullptr;}
}

