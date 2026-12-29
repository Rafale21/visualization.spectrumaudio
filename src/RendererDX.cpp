#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "Renderer.h"
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <cstring>
using Microsoft::WRL::ComPtr;
namespace
{
class DXRenderer final : public Renderer
{
  ComPtr<ID3D11DeviceContext> ctx;
  ComPtr<ID3D11VertexShader> vs;
  ComPtr<ID3D11PixelShader> ps;
  ComPtr<ID3D11InputLayout> layout;
  ComPtr<ID3D11Buffer> vb;
  ComPtr<ID3D11Texture2D> texture, palette;
  ComPtr<ID3D11ShaderResourceView> view, colors;
  ComPtr<ID3D11SamplerState> sampler;
  ComPtr<ID3D11RasterizerState> raster;
  ComPtr<ID3D11DepthStencilState> depth;
  int iw = 0, ih = 0;

public:
  bool init(void *device, int w, int h) override
  {
    if (!device)
      return false;
    ctx = static_cast<ID3D11DeviceContext *>(device);
    ComPtr<ID3D11Device> d;
    ctx->GetDevice(d.GetAddressOf());
    iw = w;
    ih = h;
    const char *source = "struct V{float4 p:SV_POSITION;float2 t:TEXCOORD0;}; V vert(float2 "
                         "p:POSITION,float2 t:TEXCOORD0){V o;o.p=float4(p,0,1);o.t=t;return o;} "
                         "Texture2D img:register(t0); Texture2D lut:register(t1);SamplerState "
                         "smp:register(s0);float4 pix(V "
                         "i):SV_TARGET{return "
                         "lut.SampleLevel(smp,float2((img.Sample(smp,i.t).r*255+0.5)/256,0.5),0);}";
    ComPtr<ID3DBlob> a, b;
    if (FAILED(D3DCompile(source, strlen(source), nullptr, nullptr, nullptr, "vert", "vs_4_0", 0, 0,
                          a.GetAddressOf(), nullptr)) ||
        FAILED(D3DCompile(source, strlen(source), nullptr, nullptr, nullptr, "pix", "ps_4_0", 0, 0,
                          b.GetAddressOf(), nullptr)))
      return false;
    if (FAILED(d->CreateVertexShader(a->GetBufferPointer(), a->GetBufferSize(), nullptr,
                                     vs.GetAddressOf())) ||
        FAILED(d->CreatePixelShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr,
                                    ps.GetAddressOf())))
      return false;
    D3D11_INPUT_ELEMENT_DESC el[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0}};
    if (FAILED(d->CreateInputLayout(el, 2, a->GetBufferPointer(), a->GetBufferSize(),
                                    layout.GetAddressOf())))
      return false;
    const float verts[] = {-1, 1, 0, 0, -1, -1, 0, 1, 1, 1, 1, 0, 1, -1, 1, 1};
    D3D11_BUFFER_DESC bd{};
    bd.ByteWidth = sizeof(verts);
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA sub{};
    sub.pSysMem = verts;
    if (FAILED(d->CreateBuffer(&bd, &sub, vb.GetAddressOf())))
      return false;
    D3D11_TEXTURE2D_DESC td{};
    td.Width = w;
    td.Height = h;
    td.MipLevels = td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8_UNORM;
    td.SampleDesc.Count = 1;
    td.Usage = D3D11_USAGE_DEFAULT;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    td.CPUAccessFlags = 0;
    if (FAILED(d->CreateTexture2D(&td, nullptr, texture.GetAddressOf())) ||
        FAILED(d->CreateShaderResourceView(texture.Get(), nullptr, view.GetAddressOf())))
      return false;
    td.Width = 256;
    td.Height = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    if (FAILED(d->CreateTexture2D(&td, nullptr, palette.GetAddressOf())) ||
        FAILED(d->CreateShaderResourceView(palette.Get(), nullptr, colors.GetAddressOf())))
      return false;
    D3D11_SAMPLER_DESC sd{};
    sd.Filter = D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
    sd.ComparisonFunc = D3D11_COMPARISON_NEVER;
    sd.MaxLOD = D3D11_FLOAT32_MAX;
    if (FAILED(d->CreateSamplerState(&sd, sampler.GetAddressOf())))
      return false;
    D3D11_RASTERIZER_DESC rd{};
    rd.FillMode = D3D11_FILL_SOLID;
    rd.CullMode = D3D11_CULL_NONE;
    rd.DepthClipEnable = TRUE;
    if (FAILED(d->CreateRasterizerState(&rd, raster.GetAddressOf())))
      return false;
    D3D11_DEPTH_STENCIL_DESC dd{};
    dd.DepthEnable = FALSE;
    dd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    dd.DepthFunc = D3D11_COMPARISON_ALWAYS;
    return SUCCEEDED(d->CreateDepthStencilState(&dd, depth.GetAddressOf()));
  }
  void draw(const spectrum::Strip &strip, int x, int y, int w, int h) override
  {
    if (!ctx || !depth)
      return;
    if (strip.rows)
    {
      auto upload = [&](int y, int n, int off)
      {
        D3D11_BOX box{0, UINT(y), 0, UINT(iw), UINT(y + n), 1};
        ctx->UpdateSubresource(texture.Get(), 0, &box, strip.data.data() + off * iw, iw, 0);
      };
      int n = std::min(strip.rows, ih - strip.start);
      upload(strip.start, n, 0);
      if (n < strip.rows)
        upload(0, strip.rows - n, n);
    }
    ctx->UpdateSubresource(vb.Get(), 0, nullptr, strip.vertices, 0, 0);
    // Kodi restores its own render state after visualization; preserve the viewport explicitly.
    UINT nv = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    D3D11_VIEWPORT old[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
    ctx->RSGetViewports(&nv, old);
    D3D11_VIEWPORT vp{float(x), float(y), float(w), float(h), 0, 1};
    ctx->RSSetViewports(1, &vp);
    ctx->RSSetState(raster.Get());
    ctx->OMSetDepthStencilState(depth.Get(), 0);
    ctx->OMSetBlendState(nullptr, nullptr, 0xffffffff);
    ctx->IASetInputLayout(layout.Get());
    UINT stride = 16, offset = 0;
    auto v = vb.Get();
    ctx->IASetVertexBuffers(0, 1, &v, &stride, &offset);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    ctx->VSSetShader(vs.Get(), nullptr, 0);
    ctx->PSSetShader(ps.Get(), nullptr, 0);
    auto sm = sampler.Get();
    ctx->PSSetSamplers(0, 1, &sm);
    if (strip.paletteDirty)
      ctx->UpdateSubresource(palette.Get(), 0, nullptr, strip.lut.data(), 1024, 0);
    ID3D11ShaderResourceView *sr[] = {view.Get(), colors.Get()};
    ctx->PSSetShaderResources(0, 2, sr);
    ctx->Draw(4, 0);
    sr[0] = sr[1] = nullptr;
    ctx->PSSetShaderResources(0, 2, sr);
    if (nv)
      ctx->RSSetViewports(nv, old);
  }
  void stop() override
  {
    colors.Reset();
    palette.Reset();
    view.Reset();
    texture.Reset();
    sampler.Reset();
    vb.Reset();
    layout.Reset();
    vs.Reset();
    ps.Reset();
    raster.Reset();
    depth.Reset();
    ctx.Reset();
  }
};
} // namespace
std::unique_ptr<Renderer> makeRenderer() { return std::make_unique<DXRenderer>(); }
