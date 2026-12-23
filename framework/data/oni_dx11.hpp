#pragma once
#include "oni.hpp"
#include <d3d11.h>
#include <wrl/client.h>
#include <vector>
#include "oni_frames.hpp"
namespace oni_profile {
struct Texture {
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> view;
    ~Texture(){ if (atlas==reinterpret_cast<ImTextureID>(view.Get())) atlas={}; }
    bool load(ID3D11Device* device) {
        std::vector<unsigned> pixels(320*320);
        for(int n=0;n<58;++n)for(int y=0;y<38;++y)for(int x=0;x<38;++x)
            pixels[((n/8)*40+y+1)*320+(n%8)*40+x+1]=guest_pixel(x,y,n);
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width=desc.Height=320;desc.ArraySize=desc.MipLevels=desc.SampleDesc.Count=1;
        desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        desc.Usage=D3D11_USAGE_IMMUTABLE;
        D3D11_SUBRESOURCE_DATA src{pixels.data(),320*4,0};
        Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
        if(FAILED(device->CreateTexture2D(&desc,&src,&texture))||
           FAILED(device->CreateShaderResourceView(texture.Get(),nullptr,view.ReleaseAndGetAddressOf())))return false;
        atlas=reinterpret_cast<ImTextureID>(view.Get());return true;
    }
};
}

