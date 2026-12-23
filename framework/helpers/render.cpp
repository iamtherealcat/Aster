#include "../headers/render.hpp"
#include <wincodec.h>
#include <algorithm>
#include <cstring>
#include <d3dcompiler.h>
#include "../../thirdparty/imgui/imgui.h"
#include "../../thirdparty/imgui/imgui_impl_dx11.h"

namespace aster::dx11 {
using Microsoft::WRL::ComPtr;
namespace {
Render* drawing=nullptr;               // the Render inside Draw: the draw callbacks act on it

// a triangle over the whole target; copy samples a picture, blur adds 9 samples along a step (a Gaussian of 2 texels)
constexpr char shaders[]=R"(
cbuffer Step : register(b0) { float2 step; float2 unused; };
Texture2D picture : register(t0);
SamplerState clampLinear : register(s0);
struct Out { float4 pos : SV_POSITION; float2 uv : TEXCOORD0; };
Out screen(uint id : SV_VertexID) {
    Out o;
    o.uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(o.uv * float2(2, -2) + float2(-1, 1), 0, 1);
    return o;
}
float4 copy(Out i) : SV_Target { return picture.Sample(clampLinear, i.uv); }
float4 blur(Out i) : SV_Target {
    const float w[5] = { 0.2270270, 0.1945946, 0.1216216, 0.0540541, 0.0162162 };
    float4 c = picture.Sample(clampLinear, i.uv) * w[0];
    [unroll] for (int k = 1; k < 5; k++)
        c += (picture.Sample(clampLinear, i.uv + step * k) + picture.Sample(clampLinear, i.uv - step * k)) * w[k];
    return c;
}
)";
}

bool Render::Effects(){
    if(screen)return true;
    auto compile=[&](const char* entry,const char* model,ComPtr<ID3DBlob>& code){
        ComPtr<ID3DBlob> errors;
        return SUCCEEDED(D3DCompile(shaders,sizeof shaders-1,nullptr,nullptr,nullptr,entry,model,0,0,&code,&errors));
    };
    ComPtr<ID3DBlob> vs,ps1,ps2;
    if(!compile("screen","vs_4_0",vs)||!compile("copy","ps_4_0",ps1)||!compile("blur","ps_4_0",ps2))return false;
    if(FAILED(device->CreateVertexShader(vs->GetBufferPointer(),vs->GetBufferSize(),nullptr,&screen))||
       FAILED(device->CreatePixelShader(ps1->GetBufferPointer(),ps1->GetBufferSize(),nullptr,&copy))||
       FAILED(device->CreatePixelShader(ps2->GetBufferPointer(),ps2->GetBufferSize(),nullptr,&blur)))return false;
    D3D11_BUFFER_DESC b{};
    b.ByteWidth=16;b.Usage=D3D11_USAGE_DYNAMIC;b.BindFlags=D3D11_BIND_CONSTANT_BUFFER;b.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
    D3D11_SAMPLER_DESC sd{};
    sd.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sd.AddressU=sd.AddressV=sd.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.MaxLOD=D3D11_FLOAT32_MAX;
    D3D11_RASTERIZER_DESC rd{};
    rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;rd.DepthClipEnable=TRUE;
    // the stencil: the circle writes 1, the new theme draws where it is 1
    D3D11_DEPTH_STENCIL_DESC write{};
    write.StencilEnable=TRUE;write.StencilReadMask=write.StencilWriteMask=0xff;
    write.FrontFace={D3D11_STENCIL_OP_KEEP,D3D11_STENCIL_OP_KEEP,D3D11_STENCIL_OP_REPLACE,D3D11_COMPARISON_ALWAYS};
    write.BackFace=write.FrontFace;
    D3D11_DEPTH_STENCIL_DESC use=write;
    use.StencilWriteMask=0;
    use.FrontFace={D3D11_STENCIL_OP_KEEP,D3D11_STENCIL_OP_KEEP,D3D11_STENCIL_OP_KEEP,D3D11_COMPARISON_EQUAL};
    use.BackFace=use.FrontFace;
    D3D11_DEPTH_STENCIL_DESC off{};
    D3D11_BLEND_DESC none{};
    none.RenderTarget[0].RenderTargetWriteMask=0;
    // the blend of Dear ImGui, and the blurred picture laid over at the strength of the blend factor
    D3D11_BLEND_DESC alpha{};
    auto& a=alpha.RenderTarget[0];
    a.BlendEnable=TRUE;a.SrcBlend=D3D11_BLEND_SRC_ALPHA;a.DestBlend=D3D11_BLEND_INV_SRC_ALPHA;a.BlendOp=D3D11_BLEND_OP_ADD;
    a.SrcBlendAlpha=D3D11_BLEND_ONE;a.DestBlendAlpha=D3D11_BLEND_INV_SRC_ALPHA;a.BlendOpAlpha=D3D11_BLEND_OP_ADD;
    a.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
    D3D11_BLEND_DESC over=alpha;
    auto& o=over.RenderTarget[0];
    o.SrcBlend=o.SrcBlendAlpha=D3D11_BLEND_BLEND_FACTOR;o.DestBlend=o.DestBlendAlpha=D3D11_BLEND_INV_BLEND_FACTOR;
    return SUCCEEDED(device->CreateBuffer(&b,nullptr,&step))&&SUCCEEDED(device->CreateSamplerState(&sd,&linear))&&
        SUCCEEDED(device->CreateRasterizerState(&rd,&plain))&&SUCCEEDED(device->CreateDepthStencilState(&write,&maskWrite))&&
        SUCCEEDED(device->CreateDepthStencilState(&use,&maskUse))&&SUCCEEDED(device->CreateDepthStencilState(&off,&maskOff))&&
        SUCCEEDED(device->CreateBlendState(&none,&noColor))&&SUCCEEDED(device->CreateBlendState(&alpha,&normal))&&
        SUCCEEDED(device->CreateBlendState(&over,&fade));
}

bool Render::Blur(float amount){
    if(amount<=.001f||!Effects())return false;
    ComPtr<ID3D11Resource> buffer;
    target->GetResource(&buffer);
    ComPtr<ID3D11Texture2D> texture;
    if(FAILED(buffer.As(&texture)))return false;
    D3D11_TEXTURE2D_DESC desc{};
    texture->GetDesc(&desc);
    if(!picture||effectsWidth!=desc.Width||effectsHeight!=desc.Height){
        effectsWidth=desc.Width;effectsHeight=desc.Height;
        D3D11_TEXTURE2D_DESC d=desc;
        d.Usage=D3D11_USAGE_DEFAULT;d.BindFlags=D3D11_BIND_SHADER_RESOURCE;d.CPUAccessFlags=0;d.MiscFlags=0;
        if(FAILED(device->CreateTexture2D(&d,nullptr,picture.ReleaseAndGetAddressOf()))||
           FAILED(device->CreateShaderResourceView(picture.Get(),nullptr,pictureView.ReleaseAndGetAddressOf())))return false;
        for(int i=0;i<3;i++){
            D3D11_TEXTURE2D_DESC l=d;
            l.Width=std::max(1u,desc.Width/(i?4:2));l.Height=std::max(1u,desc.Height/(i?4:2));
            l.BindFlags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET;
            if(FAILED(device->CreateTexture2D(&l,nullptr,level[i].ReleaseAndGetAddressOf()))||
               FAILED(device->CreateRenderTargetView(level[i].Get(),nullptr,levelTarget[i].ReleaseAndGetAddressOf()))||
               FAILED(device->CreateShaderResourceView(level[i].Get(),nullptr,levelView[i].ReleaseAndGetAddressOf())))return false;
        }
    }
    context->CopyResource(picture.Get(),texture.Get());
    ID3D11ShaderResourceView* none=nullptr;
    context->IASetInputLayout(nullptr);
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    context->VSSetShader(screen.Get(),nullptr,0);
    context->RSSetState(plain.Get());
    context->PSSetSamplers(0,1,linear.GetAddressOf());
    context->PSSetConstantBuffers(0,1,step.GetAddressOf());
    context->OMSetDepthStencilState(maskOff.Get(),0);
    auto pass=[&](ID3D11RenderTargetView* out,ID3D11ShaderResourceView* in,UINT w,UINT h,ID3D11PixelShader* ps,float dx,float dy){
        D3D11_MAPPED_SUBRESOURCE m{};
        if(SUCCEEDED(context->Map(step.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&m))){
            const float v[4]{dx,dy,0,0};
            std::memcpy(m.pData,v,sizeof v);
            context->Unmap(step.Get(),0);
        }
        context->PSSetShaderResources(0,1,&none);
        context->OMSetRenderTargets(1,&out,nullptr);
        const D3D11_VIEWPORT vp{0,0,float(w),float(h),0,1};
        context->RSSetViewports(1,&vp);
        context->PSSetShader(ps,nullptr,0);
        context->PSSetShaderResources(0,1,&in);
        context->Draw(3,0);
    };
    const UINT hw=std::max(1u,effectsWidth/2),hh=std::max(1u,effectsHeight/2),qw=std::max(1u,effectsWidth/4),qh=std::max(1u,effectsHeight/4);
    context->OMSetBlendState(nullptr,nullptr,0xffffffff);
    pass(levelTarget[0].Get(),pictureView.Get(),hw,hh,copy.Get(),0,0);
    pass(levelTarget[1].Get(),levelView[0].Get(),qw,qh,copy.Get(),0,0);
    pass(levelTarget[2].Get(),levelView[1].Get(),qw,qh,blur.Get(),1.f/float(qw),0);
    pass(levelTarget[1].Get(),levelView[2].Get(),qw,qh,blur.Get(),0,1.f/float(qh));
    // the blurred picture over the sharp one, at the strength of the blur
    const float factor[4]{amount,amount,amount,amount};
    context->OMSetBlendState(fade.Get(),factor,0xffffffff);
    context->PSSetShaderResources(0,1,&none);
    context->OMSetRenderTargets(1,target.GetAddressOf(),stencil.Get());
    const D3D11_VIEWPORT vp{0,0,float(effectsWidth),float(effectsHeight),0,1};
    context->RSSetViewports(1,&vp);
    context->PSSetShader(copy.Get(),nullptr,0);
    context->PSSetShaderResources(0,1,levelView[1].GetAddressOf());
    context->Draw(3,0);
    context->PSSetShaderResources(0,1,&none);
    return true;
}

void MaskWrite(const ImDrawList*,const ImDrawCmd*){
    auto* r=drawing;
    if(!r||!r->stencil||!r->Effects())return;
    r->context->ClearDepthStencilView(r->stencil.Get(),D3D11_CLEAR_STENCIL,1,0);
    r->context->OMSetDepthStencilState(r->maskWrite.Get(),1);
    r->context->OMSetBlendState(r->noColor.Get(),nullptr,0xffffffff);
}
void MaskUse(const ImDrawList*,const ImDrawCmd*){
    auto* r=drawing;
    if(!r||!r->stencil||!r->Effects())return;
    const float factor[4]{};
    r->context->OMSetDepthStencilState(r->maskUse.Get(),1);
    r->context->OMSetBlendState(r->normal.Get(),factor,0xffffffff);
}
void MaskEnd(const ImDrawList*,const ImDrawCmd*){
    if(auto* r=drawing;r&&r->maskOff)r->context->OMSetDepthStencilState(r->maskOff.Get(),0);
}
void BlurBehind(const ImDrawList*,const ImDrawCmd* cmd){
    if(!drawing||!cmd->UserCallbackData)return;
    drawing->Blur(*static_cast<const float*>(cmd->UserCallbackData));
}
// Keep the interactive path on the GPU. Only the offline capture path maps pixels.
bool Render::Compose(HWND window){
    ComPtr<IDXGIDevice> graphics;
    ComPtr<IDXGIAdapter> adapter;
    ComPtr<IDXGIFactory2> factory;
    ComPtr<IDXGISwapChain1> chain;
    ComPtr<IDXGISwapChain2> pacing;
    RECT rect{};
    if(!GetClientRect(window,&rect))return false;
    DXGI_SWAP_CHAIN_DESC1 desc{};
    desc.Width=rect.right;desc.Height=rect.bottom;
    desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count=1;
    desc.BufferCount=2;
    desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    desc.AlphaMode=DXGI_ALPHA_MODE_PREMULTIPLIED;
    desc.Flags=DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT;
    if(FAILED(device.As(&graphics))||FAILED(graphics->GetAdapter(&adapter))||
       FAILED(adapter->GetParent(IID_PPV_ARGS(&factory)))||
       FAILED(factory->CreateSwapChainForComposition(device.Get(),&desc,nullptr,&chain))||
       FAILED(chain.As(&pacing))||FAILED(pacing->SetMaximumFrameLatency(1))||
       FAILED(DCompositionCreateDevice(graphics.Get(),IID_PPV_ARGS(&compositor)))||
       FAILED(compositor->CreateTargetForHwnd(window,TRUE,&surface))||
       FAILED(compositor->CreateVisual(&visual))||
       FAILED(visual->SetContent(chain.Get()))||FAILED(surface->SetRoot(visual.Get()))||
       FAILED(compositor->Commit())||FAILED(chain.As(&swap)))return false;
    ready=pacing->GetFrameLatencyWaitableObject();
    return ready!=nullptr;
}
bool Render::Wait()const{
    return !ready || WaitForSingleObject(ready,1000)!=WAIT_FAILED;
}
bool Render::Present(){
    return SUCCEEDED(swap->Present(1,0));
}
bool Render::Init(HWND window,bool interactive) {
    auto makeDevice=[&](D3D_DRIVER_TYPE type){
        return D3D11CreateDevice(nullptr,type,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,nullptr,0,
            D3D11_SDK_VERSION,device.ReleaseAndGetAddressOf(),nullptr,context.ReleaseAndGetAddressOf());
    };
    if(FAILED(makeDevice(D3D_DRIVER_TYPE_HARDWARE))&&FAILED(makeDevice(D3D_DRIVER_TYPE_WARP)))return false;
    if(interactive){
        if(Compose(window))return Resize();
        visual.Reset();surface.Reset();compositor.Reset();swap.Reset();
        SetWindowLongPtrW(window,GWL_EXSTYLE,GetWindowLongPtrW(window,GWL_EXSTYLE)&~WS_EX_NOREDIRECTIONBITMAP);
    }
    DXGI_SWAP_CHAIN_DESC desc{};
    desc.BufferCount=2;
    desc.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.OutputWindow=window;
    desc.SampleDesc.Count=1;
    desc.Windowed=TRUE;
    desc.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
    ComPtr<IDXGIDevice> graphics;
    ComPtr<IDXGIAdapter> adapter;
    ComPtr<IDXGIFactory> factory;
    if(FAILED(device.As(&graphics))||FAILED(graphics->GetAdapter(&adapter))||
       FAILED(adapter->GetParent(IID_PPV_ARGS(&factory)))||
       FAILED(factory->CreateSwapChain(device.Get(),&desc,&swap)))return false;
    ComPtr<IDXGIDevice1> pacing;
    if(SUCCEEDED(graphics.As(&pacing)))pacing->SetMaximumFrameLatency(1);
    return Resize();
}
bool Render::Resize(UINT w,UINT h) {
    target.Reset();
    staging.Reset();
    stencil.Reset();
    depth.Reset();
    context->OMSetRenderTargets(0,nullptr,nullptr);
    if(w && h && FAILED(swap->ResizeBuffers(0,w,h,DXGI_FORMAT_UNKNOWN,ready?DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT:0))) return false;
    ComPtr<ID3D11Texture2D> buffer;
    if(FAILED(swap->GetBuffer(0,IID_PPV_ARGS(&buffer)))||FAILED(device->CreateRenderTargetView(buffer.Get(),nullptr,&target)))return false;
    // the stencil of the theme reveal, as large as the picture
    D3D11_TEXTURE2D_DESC desc{};
    buffer->GetDesc(&desc);
    width=desc.Width;height=desc.Height;
    desc.Format=DXGI_FORMAT_D24_UNORM_S8_UINT;
    desc.BindFlags=D3D11_BIND_DEPTH_STENCIL;
    desc.MipLevels=1;desc.ArraySize=1;desc.Usage=D3D11_USAGE_DEFAULT;desc.CPUAccessFlags=0;desc.MiscFlags=0;
    if(FAILED(device->CreateTexture2D(&desc,nullptr,&depth))||FAILED(device->CreateDepthStencilView(depth.Get(),nullptr,&stencil))){
        depth.Reset();stencil.Reset();
    }
    return true;
}
void Render::Draw(bool content) {
    constexpr float clear[]={0,0,0,0};
    context->OMSetRenderTargets(1,target.GetAddressOf(),stencil.Get());
    context->ClearRenderTargetView(target.Get(),clear);
    if(stencil)context->ClearDepthStencilView(stencil.Get(),D3D11_CLEAR_STENCIL,1,0);
    drawing=this;
    if(content)ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    drawing=nullptr;
}
bool Render::Read(UINT x,UINT y,UINT width,UINT height) {
    ComPtr<ID3D11Texture2D> buffer;
    if(FAILED(swap->GetBuffer(0,IID_PPV_ARGS(&buffer)))) return false;
    D3D11_TEXTURE2D_DESC desc{};
    buffer->GetDesc(&desc);
    if(x+width>desc.Width || y+height>desc.Height) return false;
    if(!staging) {
        desc.Usage=D3D11_USAGE_STAGING;
        desc.BindFlags=0;
        desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        desc.MiscFlags=0;
        if(FAILED(device->CreateTexture2D(&desc,nullptr,&staging))) return false;
    }
    context->CopyResource(staging.Get(),buffer.Get());
    D3D11_MAPPED_SUBRESOURCE mapped{};
    if(FAILED(context->Map(staging.Get(),0,D3D11_MAP_READ,0,&mapped))) return false;
    const UINT stride=width*4;
    pixels.resize(stride*height);
    for(UINT j=0;j<height;++j) {
        const auto* src=static_cast<BYTE*>(mapped.pData)+(y+j)*mapped.RowPitch+4*x;
        std::memcpy(pixels.data()+j*stride,src,stride);
    }
    context->Unmap(staging.Get(),0);
    return true;
}
bool Render::Capture(UINT x,UINT y,UINT width,UINT height,const std::filesystem::path& png) {
    if(!Read(x,y,width,height))return false;
    const UINT stride=width*4;
    if(png.empty()) {
        DWORD written=0;
        const HANDLE pipe=GetStdHandle(STD_OUTPUT_HANDLE);
        return GetFileType(pipe)==FILE_TYPE_PIPE &&
            WriteFile(pipe,pixels.data(),static_cast<DWORD>(pixels.size()),&written,nullptr) && written==pixels.size();
    }
    ComPtr<IWICImagingFactory> factory;
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapEncoder> encoder;
    ComPtr<IWICBitmapFrameEncode> frame;
    for(size_t i=0;i<pixels.size();i+=4) std::swap(pixels[i],pixels[i+2]);
    WICPixelFormatGUID format=GUID_WICPixelFormat32bppBGRA;
    return SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory))) &&
        SUCCEEDED(factory->CreateStream(&stream)) &&
        SUCCEEDED(stream->InitializeFromFilename(png.c_str(),GENERIC_WRITE)) &&
        SUCCEEDED(factory->CreateEncoder(GUID_ContainerFormatPng,nullptr,&encoder)) &&
        SUCCEEDED(encoder->Initialize(stream.Get(),WICBitmapEncoderNoCache)) &&
        SUCCEEDED(encoder->CreateNewFrame(&frame,nullptr)) && SUCCEEDED(frame->Initialize(nullptr)) &&
        SUCCEEDED(frame->SetSize(width,height)) && SUCCEEDED(frame->SetPixelFormat(&format)) &&
        IsEqualGUID(format,GUID_WICPixelFormat32bppBGRA) &&
        SUCCEEDED(frame->WritePixels(height,stride,static_cast<UINT>(pixels.size()),pixels.data())) &&
        SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());
}
}
