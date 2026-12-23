#pragma once
#include <d3d11.h>
#include <dcomp.h>
#include <dxgi1_3.h>
#include <wrl/client.h>
#include <filesystem>
#include <vector>
#include "../../thirdparty/imgui/imgui.h"

namespace aster::dx11 {
struct Render {
    Microsoft::WRL::ComPtr<ID3D11Device> device;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> context;
    Microsoft::WRL::ComPtr<IDXGISwapChain> swap;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> target;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> staging;
    std::vector<BYTE> pixels;
    Microsoft::WRL::ComPtr<IDCompositionDevice> compositor;
    Microsoft::WRL::ComPtr<IDCompositionTarget> surface;
    Microsoft::WRL::ComPtr<IDCompositionVisual> visual;
    HANDLE ready=nullptr;
    // the stencil of the theme reveal and the textures of the blur behind the settings window (render.cpp)
    Microsoft::WRL::ComPtr<ID3D11Texture2D> depth;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilView> stencil;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> maskWrite,maskUse,maskOff;
    Microsoft::WRL::ComPtr<ID3D11BlendState> noColor,normal,fade;
    Microsoft::WRL::ComPtr<ID3D11RasterizerState> plain;
    Microsoft::WRL::ComPtr<ID3D11SamplerState> linear;
    Microsoft::WRL::ComPtr<ID3D11VertexShader> screen;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> copy,blur;
    Microsoft::WRL::ComPtr<ID3D11Buffer> step;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> picture;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> pictureView;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> level[3];          // half, quarter, quarter
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> levelTarget[3];
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> levelView[3];
    UINT width=0,height=0,effectsWidth=0,effectsHeight=0;
    ~Render(){if(ready)CloseHandle(ready);}
    bool Effects();                     // the states and shaders of the two effects
    bool Blur(float amount);            // blurs what is drawn so far and lays it over it at this strength
    bool Init(HWND window,bool interactive);
    bool Compose(HWND window);
    bool Wait()const;
    bool Present();
    bool Resize(UINT width=0,UINT height=0);
    void Draw(bool content=true);       // false clears the picture only
    bool Read(UINT x,UINT y,UINT width,UINT height);
    bool Capture(UINT x,UINT y,UINT width,UINT height,const std::filesystem::path& png={});
};
// Draw callbacks for the menu (Assets): the reveal of a theme writes a circle into the stencil and draws the new theme
// only inside it; the settings window blurs the picture behind it. They act on the Render that draws the frame.
void MaskWrite(const ImDrawList*,const ImDrawCmd*);
void MaskUse(const ImDrawList*,const ImDrawCmd*);
void MaskEnd(const ImDrawList*,const ImDrawCmd*);
void BlurBehind(const ImDrawList*,const ImDrawCmd*);
}
