#pragma once
#include "render.hpp"
#include <wincodec.h>
#include <utility>
#include <vector>

namespace aster::dx11 {
// Font files and the background loop from the resources of the program, and a picture from a file for the backdrop of
// the replay.
struct Textures {
    Microsoft::WRL::ComPtr<IWICImagingFactory> factory;
    static std::pair<const BYTE*,DWORD> Bytes(HINSTANCE instance,int id){
        const HRSRC info=FindResourceW(instance,MAKEINTRESOURCEW(id),RT_RCDATA);
        if(!info)return {};
        return {static_cast<const BYTE*>(LockResource(LoadResource(instance,info))),SizeofResource(instance,info)};
    }
    bool Init(){
        return SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)));
    }
    bool File(Render& render,const std::filesystem::path& path,Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& view){
        Microsoft::WRL::ComPtr<IWICBitmapDecoder> decoder;
        if(!factory||FAILED(factory->CreateDecoderFromFilename(path.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnDemand,&decoder)))
            return false;
        return Upload(render,decoder.Get(),view);
    }
    // a picture from the resources of the program (the background loop)
    bool Memory(Render& render,const BYTE* data,DWORD size,Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& view){
        Microsoft::WRL::ComPtr<IWICStream> stream;
        Microsoft::WRL::ComPtr<IWICBitmapDecoder> decoder;
        if(!factory||!data||!size||FAILED(factory->CreateStream(&stream))||
           FAILED(stream->InitializeFromMemory(const_cast<BYTE*>(data),size))||
           FAILED(factory->CreateDecoderFromStream(stream.Get(),nullptr,WICDecodeMetadataCacheOnDemand,&decoder)))return false;
        return Upload(render,decoder.Get(),view);
    }
    bool Upload(Render& render,IWICBitmapDecoder* decoder,Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& view){
        using Microsoft::WRL::ComPtr;
        ComPtr<IWICBitmapFrameDecode> frame;
        ComPtr<IWICFormatConverter> convert;
        UINT w=0,h=0;
        if(FAILED(decoder->GetFrame(0,&frame))||FAILED(factory->CreateFormatConverter(&convert))||
           FAILED(convert->Initialize(frame.Get(),GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom))||
           FAILED(convert->GetSize(&w,&h))||!w||!h||w>8192||h>8192)return false;
        std::vector<BYTE> pixels(size_t(w)*h*4);
        if(FAILED(convert->CopyPixels(nullptr,w*4,UINT(pixels.size()),pixels.data())))return false;
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width=w;desc.Height=h;
        desc.MipLevels=desc.ArraySize=desc.SampleDesc.Count=1;
        desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA data{pixels.data(),w*4,0};
        ComPtr<ID3D11Texture2D> texture;
        if(FAILED(render.device->CreateTexture2D(&desc,&data,&texture)))return false;
        return SUCCEEDED(render.device->CreateShaderResourceView(texture.Get(),nullptr,&view));
    }
};
}
