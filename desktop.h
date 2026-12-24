NOTIFYICONDATAW tray{};
bool trayAdded=false;
void hideTray(){if(trayAdded){Shell_NotifyIconW(NIM_DELETE,&tray);trayAdded=false;}}
void showTray(){
 if(trayAdded)return;tray={};tray.cbSize=sizeof(tray);tray.hWnd=windowHandle;tray.uID=1;
 tray.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP;tray.uCallbackMessage=WM_APP+2;tray.hIcon=appIcon;
 wcscpy_s(tray.szTip,L"Deezer Status");trayAdded=Shell_NotifyIconW(NIM_ADD,&tray)!=FALSE;
}
void toggle(){enabled=!enabled.load();}
LRESULT CALLBACK wndproc(HWND h,UINT m,WPARAM w,LPARAM l) {
 if(ImGui::GetCurrentContext()&&ImGui_ImplWin32_WndProcHandler(h,m,w,l))return true;
 switch(m) {
 case WM_SIZE:
  if(device&&swapChain&&w!=SIZE_MINIMIZED){
   releaseTarget();context->OMSetRenderTargets(0,nullptr,nullptr);
   if(SUCCEEDED(swapChain->ResizeBuffers(0,0,0,DXGI_FORMAT_UNKNOWN,0)))createTarget();
  }return 0;
 case WM_ERASEBKGND:return 1;
 case WM_APP+1:
  {std::lock_guard<std::mutex> lock(guard);if(display==L"Rien en écoute"&&shownBitmap){DeleteObject(shownBitmap);shownBitmap=nullptr;textureDirty=true;}}return 0;
 case WM_APP+3:
  {std::lock_guard<std::mutex> lock(guard);HBITMAP old=shownBitmap;shownBitmap=pendingBitmap;pendingBitmap=nullptr;
   if(old)DeleteObject(old);textureDirty=true;}return 0;
 case WM_CLOSE:
  showTray();if(trayAdded){ShowWindow(h,SW_HIDE);return 0;}DestroyWindow(h);return 0;
 case WM_APP+4:DestroyWindow(h);return 0;
 case WM_APP+2:
  if(l==WM_LBUTTONUP||l==WM_LBUTTONDBLCLK){hideTray();ShowWindow(h,SW_SHOW);SetForegroundWindow(h);}
  else if(l==WM_RBUTTONUP){
   POINT p;GetCursorPos(&p);HMENU menu=CreatePopupMenu();AppendMenuW(menu,MF_STRING,201,L"Ouvrir");
   AppendMenuW(menu,MF_STRING,202,L"Activer / désactiver");AppendMenuW(menu,MF_STRING,203,L"Quitter");
   SetForegroundWindow(h);int cmd=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,p.x,p.y,0,h,nullptr);
   DestroyMenu(menu);if(cmd==201){hideTray();ShowWindow(h,SW_SHOW);SetForegroundWindow(h);}if(cmd==202)toggle();if(cmd==203)DestroyWindow(h);
  }return 0;
 case WM_DESTROY:stopping=true;hideTray();PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(h,m,w,l);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show) {
 SetProcessDPIAware();scaleUI=(float)GetDpiForSystem()/96.0f;
 appIcon=LoadIconW(instance,MAKEINTRESOURCEW(101));
 WNDCLASSW wc{};wc.lpfnWndProc=wndproc;wc.hInstance=instance;wc.hIcon=appIcon;
 wc.lpszClassName=L"DeezerStatusImGui";wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
 if(!RegisterClassW(&wc))return 1;
 windowHandle=CreateWindowExW(WS_EX_APPWINDOW,wc.lpszClassName,L"Deezer Status",
  WS_POPUP|WS_MINIMIZEBOX|WS_SYSMENU,CW_USEDEFAULT,CW_USEDEFAULT,
  (int)(600*scaleUI),(int)(520*scaleUI),nullptr,nullptr,instance,nullptr);
 if(!windowHandle)return 1;
 if(!initGraphics(windowHandle)){MessageBoxW(windowHandle,L"Impossible d'initialiser DirectX 11.",L"Deezer Status",MB_OK|MB_ICONERROR);DestroyWindow(windowHandle);return 1;}
 IMGUI_CHECKVERSION();ImGui::CreateContext();
 auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.LogFilename=nullptr;
 ImFontConfig cfg;cfg.OversampleH=3;cfg.OversampleV=2;
 normalFont=io.Fonts->AddFontFromFileTTF("C:/Windows/Fonts/segoeui.ttf",16*scaleUI,&cfg);
 if(!normalFont)normalFont=io.Fonts->AddFontDefault();
 headingFont=io.Fonts->AddFontFromFileTTF("C:/Windows/Fonts/segoeuib.ttf",23*scaleUI,&cfg);
 if(!headingFont)headingFont=normalFont;
 ImGui::GetStyle().AntiAliasedFill=true;
 ImGui_ImplWin32_Init(windowHandle);ImGui_ImplDX11_Init(device,context);
 std::thread background(worker);ShowWindow(windowHandle,show);UpdateWindow(windowHandle);
 bool running=true;
 while(running){
  MSG msg;while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
   if(msg.message==WM_QUIT){running=false;break;}TranslateMessage(&msg);DispatchMessageW(&msg);
  }
  if(!running)break;
  if(!IsWindowVisible(windowHandle)||IsIconic(windowHandle)){WaitMessage();continue;}
  updateTexture();
  ImGui_ImplDX11_NewFrame();ImGui_ImplWin32_NewFrame();ImGui::NewFrame();
  drawUI();ImGui::Render();
  const float clear[]={0.067f,0.071f,0.114f,1.0f};
  if(target){context->OMSetRenderTargets(1,&target,nullptr);context->ClearRenderTargetView(target,clear);
   ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());swapChain->Present(1,0);}
 }
 stopping=true;background.join();
 ImGui_ImplDX11_Shutdown();ImGui_ImplWin32_Shutdown();ImGui::DestroyContext();
 if(coverTexture)coverTexture->Release();releaseTarget();if(swapChain)swapChain->Release();
 if(context)context->Release();if(device)device->Release();
 if(shownBitmap)DeleteObject(shownBitmap);if(pendingBitmap)DeleteObject(pendingBitmap);return 0;
}
