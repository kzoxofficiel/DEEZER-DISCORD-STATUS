#include <d3d11.h>
#include <dxgi.h>
#include "imgui/imgui.h"
#include "imgui/backends/imgui_impl_win32.h"
#include "imgui/backends/imgui_impl_dx11.h"
#pragma comment(lib,"d3d11.lib")
#pragma comment(lib,"dxgi.lib")
#pragma comment(lib,"dwmapi.lib")
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND,UINT,WPARAM,LPARAM);
HICON appIcon=nullptr;
ID3D11Device* device=nullptr;
ID3D11DeviceContext* context=nullptr;
IDXGISwapChain* swapChain=nullptr;
ID3D11RenderTargetView* target=nullptr;
ID3D11ShaderResourceView* coverTexture=nullptr;
bool textureDirty=true;
float scaleUI=1.0f;
void releaseTarget(){if(target){target->Release();target=nullptr;}}
void createTarget(){ID3D11Texture2D* back=nullptr;if(SUCCEEDED(swapChain->GetBuffer(0,IID_PPV_ARGS(&back)))){device->CreateRenderTargetView(back,nullptr,&target);back->Release();}}
bool initGraphics(HWND h) {
 DXGI_SWAP_CHAIN_DESC d{};d.BufferCount=2;d.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
 d.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;d.OutputWindow=h;d.SampleDesc.Count=1;d.Windowed=TRUE;d.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
 D3D_FEATURE_LEVEL level;const D3D_FEATURE_LEVEL levels[]={D3D_FEATURE_LEVEL_11_0,D3D_FEATURE_LEVEL_10_0};
 HRESULT hr=D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,levels,2,D3D11_SDK_VERSION,&d,&swapChain,&device,&level,&context);
 if(FAILED(hr))hr=D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,levels,2,D3D11_SDK_VERSION,&d,&swapChain,&device,&level,&context);
 if(FAILED(hr))return false;createTarget();return target!=nullptr;
}
void updateTexture() {
 if(!textureDirty)return;textureDirty=false;
 if(coverTexture){coverTexture->Release();coverTexture=nullptr;}
 if(!shownBitmap)return;
 DIBSECTION dib{};if(!GetObjectW(shownBitmap,sizeof(dib),&dib)||!dib.dsBm.bmBits)return;
 D3D11_TEXTURE2D_DESC desc{};desc.Width=dib.dsBm.bmWidth;desc.Height=abs(dib.dsBm.bmHeight);desc.MipLevels=1;desc.ArraySize=1;
 desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;desc.SampleDesc.Count=1;desc.Usage=D3D11_USAGE_DEFAULT;desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
 D3D11_SUBRESOURCE_DATA data{};data.pSysMem=dib.dsBm.bmBits;data.SysMemPitch=dib.dsBm.bmWidthBytes;
 ID3D11Texture2D* tex=nullptr;if(SUCCEEDED(device->CreateTexture2D(&desc,&data,&tex))){device->CreateShaderResourceView(tex,nullptr,&coverTexture);tex->Release();}
}
ImFont* normalFont=nullptr;ImFont* headingFont=nullptr;
ImU32 ink(int r,int g,int b,int a=255){return IM_COL32(r,g,b,a);}
ImVec2 point(float x,float y){return ImVec2(x*scaleUI,y*scaleUI);}
ImVec2 plus(ImVec2 a,ImVec2 b){return ImVec2(a.x+b.x,a.y+b.y);}
void drawLogo(ImDrawList* dl,ImVec2 origin,float factor) {
 auto p=[&](float x,float y){return plus(origin,point(x*factor,y*factor));};
 const ImU32 colors[]={ink(168,112,255),ink(239,101,181),ink(255,163,91),ink(75,218,191),ink(92,167,255)};
 dl->AddRectFilled(p(8,8),p(248,248),ink(51,30,95),56*factor*scaleUI);
 for(int col=0;col<5;col++)for(int row=0;row<7-col;row++)
  dl->AddRectFilled(p(40+36*col,202-21*row),p(66+36*col,218-21*row),colors[col],4*factor*scaleUI);
}
void drawUI() {
 ImGui::SetNextWindowPos(ImVec2(0,0));ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
 ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(0,0));
 ImGui::Begin("##main",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoBringToFrontOnFocus);
 auto* dl=ImGui::GetWindowDrawList();ImVec2 base=ImGui::GetWindowPos();
 auto p=[&](float x,float y){return plus(base,point(x,y));};
 auto box=[&](float x,float y,float x2,float y2,ImU32 c,float r){dl->AddRectFilled(p(x,y),p(x2,y2),c,r*scaleUI);};
 auto text=[&](float x,float y,const std::wstring& value,ImU32 c,bool heading=false) {
  auto s=utf(value);ImFont* font=heading?headingFont:normalFont;
  dl->AddText(font,font->FontSize,p(x,y),c,s.c_str());
 };
 auto button=[&](const char* id,float x,float y,float w,float h,const char* label,ImU32 normal,ImU32 hover) {
  ImGui::SetCursorScreenPos(p(x,y));ImGui::InvisibleButton(id,point(w,h));
  bool clicked=ImGui::IsItemClicked();bool hot=ImGui::IsItemHovered();
  box(x,y,x+w,y+h,hot?hover:normal,9);
  auto size=ImGui::CalcTextSize(label);dl->AddText(ImVec2(p(x,y).x+(w*scaleUI-size.x)/2,p(x,y).y+(h*scaleUI-size.y)/2),ink(246,244,255),label);
  return clicked;
 };
 box(0,0,600,520,ink(17,18,29),0);
 box(0,0,600,58,ink(24,25,40),0);
 drawLogo(dl,p(14,7),0.17f);
 text(62,18,L"Deezer Status",ink(241,238,255),true);
 // Drag the custom title bar.
 ImGui::SetCursorScreenPos(p(0,0));ImGui::InvisibleButton("##drag",point(492,58));
 static POINT mouseStart{};static RECT windowStart{};
 if(ImGui::IsItemActivated()){GetCursorPos(&mouseStart);GetWindowRect(windowHandle,&windowStart);}
 if(ImGui::IsItemActive()&&ImGui::IsMouseDragging(ImGuiMouseButton_Left,2)){
  POINT now;GetCursorPos(&now);SetWindowPos(windowHandle,nullptr,windowStart.left+now.x-mouseStart.x,windowStart.top+now.y-mouseStart.y,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
 }
 if(button("##min",500,10,40,36,"-",ink(37,39,58),ink(70,65,101)))ShowWindow(windowHandle,SW_MINIMIZE);
 if(button("##close",546,10,40,36,"x",ink(37,39,58),ink(177,64,92)))PostMessageW(windowHandle,WM_CLOSE,0,0);
 text(26,79,L"Présence musicale",ink(246,243,255),true);
 text(26,110,L"Partage ton écoute Deezer sur Discord.",ink(167,167,192));
 bool on=enabled.load();std::wstring st,desc,elapsed;
 {std::lock_guard<std::mutex> l(guard);st=status;desc=display;elapsed=timeDisplay;}
 box(24,151,576,194,ink(34,36,55),11);
 dl->AddCircleFilled(p(43,173),5*scaleUI,on?ink(90,224,184):ink(137,137,161));
 text(58,162,st,on?ink(142,237,201):ink(184,184,205));
 text(26,211,L"LECTURE ACTUELLE",ink(164,150,230));
 box(24,239,576,378,ink(34,36,55),14);
 box(38,254,144,360,ink(54,39,92),10);
 if(coverTexture)dl->AddImage((ImTextureID)(intptr_t)coverTexture,p(38,254),p(144,360),ImVec2(0,0),ImVec2(1,1),ink(255,255,255));
 else drawLogo(dl,p(44,260),0.37f);
 auto split=desc.find(L'\n');
 std::wstring title=split==std::wstring::npos?desc:desc.substr(0,split);
 std::wstring artist=split==std::wstring::npos?L"Lance Deezer et active la présence.":desc.substr(split+1);
 // Clip long track names inside the card.
 dl->PushClipRect(p(159,248),p(560,363),true);
 text(161,253,on?L"EN ÉCOUTE":L"APERÇU",ink(175,153,255));
 text(161,279,title,ink(246,243,255),true);
 text(161,317,artist,ink(180,180,205));
 text(161,343,elapsed,ink(121,225,190));
 dl->PopClipRect();
 if(button("##toggle",24,400,364,48,on?"Désactiver la présence":"Activer la présence",on?ink(118,58,110):ink(108,69,219),ink(133,89,239)))toggle();
 if(button("##quit",400,400,176,48,"Quitter",ink(37,39,58),ink(70,65,101)))PostMessageW(windowHandle,WM_APP+4,0,0);
 text(26,474,L"La croix réduit l’application dans la zone de notification.",ink(145,145,169));
 ImGui::End();ImGui::PopStyleVar();
}



