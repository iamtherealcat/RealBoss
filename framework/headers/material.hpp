#pragma once
#include "render.hpp"
#include "../settings/layout.hpp"
#include <d3dcompiler.h>
#include <wincodec.h>
namespace studio::dx11 {
using Microsoft::WRL::ComPtr;
struct Material {
    ComPtr<ID3D11PixelShader> ps;
    ComPtr<ID3D11VertexShader> vs;
    ComPtr<ID3D11Buffer> constants;
    ComPtr<ID3D11RenderTargetView> target;
    ComPtr<ID3D11ShaderResourceView> image, art[5];
    static constexpr UINT width=1280,height=720;
    bool setup(Render &r, Effect &effect, HINSTANCE){
        auto d=r.device.Get();
        const char *source = R"MAT(
cbuffer Clock:register(b0){float now;float3 pad;}
struct V{float4 p:SV_Position;float2 uv:TEXCOORD0;};
V vertex(uint id:SV_VertexID){V v;v.uv=float2((id<<1)&2,id&2);v.p=float4(v.uv*float2(2,-2)+float2(-1,1),0,1);return v;}

float3 surface(float2 uv, float t){return float3(.03,.03,.04);}
float4 pixel(V v):SV_Target {return float4(surface(v.uv,now),1);}
)MAT";
        ComPtr<ID3DBlob> a, b;
        if (FAILED(D3DCompile(source, strlen(source), nullptr, nullptr, nullptr, "vertex", "vs_5_0", 0, 0, &a,
                              nullptr)) ||
            FAILED(D3DCompile(source, strlen(source), nullptr, nullptr, nullptr, "pixel", "ps_5_0", 0, 0, &b,
                              nullptr)) ||
            FAILED(d->CreateVertexShader(a->GetBufferPointer(), a->GetBufferSize(), nullptr, &vs)) ||
            FAILED(d->CreatePixelShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &ps)))
            return false;
        D3D11_BUFFER_DESC cb{};
        cb.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        cb.ByteWidth = 16;
        D3D11_TEXTURE2D_DESC t{};
        t.Width = width;
        t.Height = height;
        t.ArraySize = t.MipLevels = t.SampleDesc.Count = 1;
        t.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        t.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        ComPtr<ID3D11Texture2D> tex;
        if (FAILED(d->CreateBuffer(&cb, nullptr, &constants)) ||
            FAILED(d->CreateTexture2D(&t, nullptr, &tex)) ||
            FAILED(d->CreateRenderTargetView(tex.Get(), nullptr, &target)) ||
            FAILED(d->CreateShaderResourceView(tex.Get(), nullptr, &image)))
            return false;
        effect.material = (ImTextureID)image.Get();
        return true;
    }
    void draw(Render &r, float time) {
        auto c = r.context.Get();
        D3D11_VIEWPORT vp{0, 0, float(width), float(height), 0, 1};
        float t[4] = {time};
        c->UpdateSubresource(constants.Get(), 0, nullptr, t, 0, 0);
        c->RSSetViewports(1, &vp);
        c->OMSetRenderTargets(1, target.GetAddressOf(), nullptr);
        c->OMSetBlendState(nullptr, nullptr, 0xffffffff);
        c->RSSetState(nullptr);
        c->IASetInputLayout(nullptr);
        c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        c->VSSetShader(vs.Get(), nullptr, 0);
        c->PSSetShader(ps.Get(), nullptr, 0);
        c->PSSetConstantBuffers(0, 1, constants.GetAddressOf());
        c->Draw(3, 0);
    }
};
} // namespace studio::dx11
