#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <oleauto.h>
#include <wincodec.h>
#include <wrl/client.h>
#include "FFGLSDK.h"
#include <string>
#include <vector>
#include <filesystem>
#include <algorithm>
using Microsoft::WRL::ComPtr;
using namespace ffglex;
static HRESULT call(IDispatch* d,const wchar_t* name,WORD flags,VARIANT* out,std::vector<VARIANT> args={}) {
 if(!d)return E_POINTER; DISPID id; LPOLESTR n=const_cast<LPOLESTR>(name);
 HRESULT hr=d->GetIDsOfNames(IID_NULL,&n,1,LOCALE_USER_DEFAULT,&id);
 if(FAILED(hr))return hr;
 std::reverse(args.begin(),args.end()); DISPPARAMS p={args.data(),nullptr,(UINT)args.size(),0};
 return d->Invoke(id,IID_NULL,LOCALE_USER_DEFAULT,flags,&p,out,nullptr,nullptr);
}
static VARIANT num(long x){VARIANT v;VariantInit(&v);v.vt=VT_I4;v.lVal=x;return v;}
static VARIANT str(const std::wstring& s){VARIANT v;VariantInit(&v);v.vt=VT_BSTR;v.bstrVal=SysAllocString(s.c_str());return v;}
static ComPtr<IDispatch> object(IDispatch* d,const wchar_t* n,WORD f,std::vector<VARIANT> a={}){
 VARIANT v;VariantInit(&v);ComPtr<IDispatch> r;
 if(SUCCEEDED(call(d,n,f,&v,a))&&v.vt==VT_DISPATCH)r=v.pdispVal;
 VariantClear(&v);return r;
}
class DortaPPTPlayer:public CFFGLPlugin{
 std::string path; int slide=1,count=0; bool dirty=true; GLuint tex=0; FFGLShader shader; FFGLScreenQuad quad;
 ComPtr<IDispatch> app,deck; bool com=false; bool ready=false; bool comAttempted=false;
 void close(){if(deck)call(deck.Get(),L"Close",DISPATCH_METHOD,nullptr);deck.Reset();app.Reset();count=0;}
 void log(const wchar_t* step,HRESULT hr){wchar_t msg[256];swprintf_s(msg,L"Dorta PPT Player: %s failed (HRESULT 0x%08X)\n",step,(unsigned)hr);OutputDebugStringW(msg);}\n bool load(){
 close(); if(path.empty())return false;
 CLSID cls; if(FAILED(CLSIDFromProgID(L"PowerPoint.Application",&cls)))return false;
 HRESULT createHr=CoCreateInstance(cls,nullptr,CLSCTX_LOCAL_SERVER,IID_PPV_ARGS(&app));if(FAILED(createHr)){log(L"PowerPoint activation",createHr);return false;}
 auto presentations=object(app.Get(),L"Presentations",DISPATCH_PROPERTYGET);
 auto p=str(std::filesystem::u8path(path).wstring());
 deck=object(presentations.Get(),L"Open",DISPATCH_METHOD,{p,num(-1),num(0),num(0)});VariantClear(&p);if(!deck){OutputDebugStringW(L"Dorta PPT Player: PowerPoint could not open presentation. Check path, PowerPoint dialogs and file access.\n");return false;}
 auto slides=object(deck.Get(),L"Slides",DISPATCH_PROPERTYGET);
 VARIANT v;VariantInit(&v);if(SUCCEEDED(call(slides.Get(),L"Count",DISPATCH_PROPERTYGET,&v))&&v.vt==VT_I4)count=v.lVal;VariantClear(&v);return count>0;
 }
 bool render(){
 if(!comAttempted){HRESULT init=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);com=SUCCEEDED(init);comAttempted=true;if(FAILED(init)&&init!=RPC_E_CHANGED_MODE)log(L"COM initialization",init);}\n if(!deck&&!load())return false;
 slide=std::clamp(slide,1,count);
 auto slides=object(deck.Get(),L"Slides",DISPATCH_PROPERTYGET);
 auto item=object(slides.Get(),L"Item",DISPATCH_METHOD|DISPATCH_PROPERTYGET,{num(slide)});
 wchar_t temp[MAX_PATH],file[MAX_PATH];if(!GetTempPathW(MAX_PATH,temp)||!GetTempFileNameW(temp,L"DPT",0,file))return false;
 DeleteFileW(file);std::wstring png=std::wstring(file)+L".png";
 auto p=str(png),fmt=str(L"PNG");HRESULT hr=call(item.Get(),L"Export",DISPATCH_METHOD,nullptr,{p,fmt});VariantClear(&p);VariantClear(&fmt);
 bool ok=false;
 if(FAILED(hr))log(L"Slide Export",hr);\n if(SUCCEEDED(hr)){
 ComPtr<IWICImagingFactory> factory;ComPtr<IWICBitmapDecoder> decoder;ComPtr<IWICBitmapFrameDecode> frame;ComPtr<IWICFormatConverter> conv;
 if(SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)))&&
 SUCCEEDED(factory->CreateDecoderFromFilename(png.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnLoad,&decoder))&&
 SUCCEEDED(decoder->GetFrame(0,&frame))&&SUCCEEDED(factory->CreateFormatConverter(&conv))&&
 SUCCEEDED(conv->Initialize(frame.Get(),GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom))){
 UINT w=0,h=0;conv->GetSize(&w,&h);if(w&&h&&w<=8192&&h<=8192){
 std::vector<unsigned char> pixels(size_t(w)*h*4);
 if(SUCCEEDED(conv->CopyPixels(nullptr,w*4,(UINT)pixels.size(),pixels.data()))){
 glBindTexture(GL_TEXTURE_2D,tex);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());glBindTexture(GL_TEXTURE_2D,0);ok=true;}}}}
 DeleteFileW(png.c_str());return ok;
 }
 public:
 DortaPPTPlayer(){SetMinInputs(0);SetMaxInputs(0);SetFileParamInfo(0,"PowerPoint",{"ppt","pptx"},"");SetParamInfo(1,"Next Slide",FF_TYPE_EVENT,0.f);SetParamInfo(2,"Previous Slide",FF_TYPE_EVENT,0.f);SetParamInfo(3,"Restart",FF_TYPE_EVENT,0.f);}
 FFResult SetTextParameter(unsigned int i,const char* v)override{if(i)return FF_FAIL;path=v?v:"";slide=1;dirty=true;reload=true;return FF_SUCCESS;}
 bool reload=true;
 char* GetTextParameter(unsigned int i)override{return i?nullptr:path.data();}
 FFResult SetFloatParameter(unsigned int i,float v)override{if(i<1||i>3)return FF_FAIL;if(v>0){if(i==1)++slide;if(i==2)slide=std::max(1,slide-1);if(i==3)slide=1;dirty=true;}return FF_SUCCESS;}
 float GetFloatParameter(unsigned int)override{return 0;}
 FFResult InitGL(const FFGLViewportStruct* vp)override{
 // Initialize COM on the rendering thread, where PowerPoint automation is used.
 if(!shader.Compile("#version 410 core\nlayout(location=0) in vec4 p;layout(location=1) in vec2 t;out vec2 uv;void main(){gl_Position=p;uv=vec2(t.x,1.0-t.y);}", "#version 410 core\nin vec2 uv;uniform sampler2D image;out vec4 c;void main(){c=texture(image,uv);}"))return FF_FAIL;
 if(!quad.Initialise())return FF_FAIL;
 glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glBindTexture(GL_TEXTURE_2D,0);
 return CFFGLPlugin::InitGL(vp);}
 FFResult ProcessOpenGL(ProcessOpenGLStruct*)override{
 if(reload){close();reload=false;}if(dirty){try{ready=render();}catch(...){ready=false;}dirty=!ready;}
 if(!ready)return FF_SUCCESS;
 ScopedShaderBinding bind(shader.GetGLID());glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,tex);glUniform1i(shader.FindUniform("image"),0);quad.Draw();glBindTexture(GL_TEXTURE_2D,0);return FF_SUCCESS;}
 FFResult DeInitGL()override{close();if(com){CoUninitialize();com=false;}comAttempted=false;if(tex)glDeleteTextures(1,&tex);tex=0;shader.FreeGLResources();quad.Release();return FF_SUCCESS;}
};
static CFFGLPluginInfo PluginInfo(PluginFactory<DortaPPTPlayer>,"DPPT","Dorta PPT Player",2,2,1,0,FF_SOURCE,"PowerPoint Player","Developed by Thiago Dorta");
