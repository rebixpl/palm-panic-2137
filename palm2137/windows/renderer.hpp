#pragma once
#include "../src/geometry.hpp"
#include "../src/ui.hpp"
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <fstream>
#include <filesystem>
#include <stdexcept>
using Microsoft::WRL::ComPtr;
namespace fs=std::filesystem;
inline void check(HRESULT hr,const char* operation){
    if(FAILED(hr)){
        char msg[256];snprintf(msg,sizeof msg,"%s (0x%08lX)",operation,(unsigned long)hr);
        throw runtime_error(msg);
    }
}
using Buffer=ComPtr<ID3D11Buffer>;
using VS=ComPtr<ID3D11VertexShader>;
using PS=ComPtr<ID3D11PixelShader>;
using Layout=ComPtr<ID3D11InputLayout>;
struct Target {
    ComPtr<ID3D11Texture2D> texture;
    ComPtr<ID3D11RenderTargetView> color;
    ComPtr<ID3D11DepthStencilView> depth;
    ComPtr<ID3D11ShaderResourceView> resource;
};
struct GPUModel {Buffer vertices;UINT solid,glass;};
struct Frame {M vp,light,inv;V4 eye,sun,info;};
struct Instance {M model;V4 paint;};
static_assert(sizeof(Frame)==240&&sizeof(Instance)==80&&sizeof(Glyph)==32);

static M look(V eye,V at,M* inverse=nullptr){
    V z=norm(eye-at),x=norm(cross3(up,z)),y=cross3(z,x);
    if(inverse)*inverse=basis(x,y,z,eye);
    return basis(V{x.x,y.x,z.x},V{x.y,y.y,z.y},V{x.z,y.z,z.z},V{-dot3(x,eye),-dot3(y,eye),-dot3(z,eye)});
}
static Frame camera(const Scene& view,const Game& g,float aspect,int map){
    float y=min(1.f,aspect*9/16)/tanf(PiF*view.lens/360),x=y/aspect,z=720.f/(.115f-720.f),d=z*.115f;
    M proj=simd_matrix(V4{x,0,0,0},V4{0,y,0,0},V4{0,0,z,-1},V4{0,0,d,0});
    M invProj=simd_matrix(V4{1/x,0,0,0},V4{0,1/y,0,0},V4{0,0,0,1/d},V4{0,0,-1,z/d});
    M invLook,cam=look(view.eye,view.aim,&invLook);
    V sun=norm(V{-.45,.79,.53});
    float r=map<0?9.f:52.f;
    M ortho=simd_matrix(V4{1/r,0,0,0},V4{0,1/r,0,0},V4{0,0,-1.f/255,0},V4{0,0,0,1});
    return {mul(proj,cam),mul(ortho,look(view.aim+sun*115,view.aim)),mul(invLook,invProj),
        vec(view.eye,g.t),vec(sun,1),V4{0,float(map),g.mode==Race?smooth(g.boost*3):0.f,0}};
}

struct Renderer {
    static constexpr auto HDR=DXGI_FORMAT_R16G16B16A16_FLOAT,Display=DXGI_FORMAT_R8G8B8A8_UNORM;
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> ctx;
    ComPtr<IDXGISwapChain> swapChain;
    ComPtr<ID3D11DepthStencilState> write,read,off;
    ComPtr<ID3D11BlendState> blend;
    ComPtr<ID3D11RasterizerState> raster,biased;
    ComPtr<ID3D11SamplerState> linearSampler,compareSampler;
    Layout shapeLayout,uiLayout;
    VS worldVert,depthVert,uiVert,screen;
    PS solid,sky,extract,bloom,overlay;
    Target light,scene,depth,ms,glow,display,atlas;
    Buffer frame,instance,letters;
    Target faces[5];
    GPUModel mesh[Count]{};
    Scene view;
    UI ui;
    int w=0,h=0,map=-99,samples=1,shadowSize=2048;
    UINT letterCapacity=0;
    bool heist=false;

    Buffer buffer(UINT size,UINT flags,const void* initial=nullptr){
        D3D11_BUFFER_DESC b{};b.ByteWidth=size;b.BindFlags=flags;
        b.Usage=initial?D3D11_USAGE_IMMUTABLE:D3D11_USAGE_DYNAMIC;
        b.CPUAccessFlags=initial?0:D3D11_CPU_ACCESS_WRITE;
        D3D11_SUBRESOURCE_DATA bytes{initial};Buffer result;
        check(device->CreateBuffer(&b,initial?&bytes:nullptr,&result),"Bufor Direct3D");
        return result;
    }
    void update(ID3D11Buffer* dst,const void* src,size_t size){
        D3D11_MAPPED_SUBRESOURCE mapped;
        check(ctx->Map(dst,0,D3D11_MAP_WRITE_DISCARD,0,&mapped),"Aktualizacja bufora");
        memcpy(mapped.pData,src,size);ctx->Unmap(dst,0);
    }
    void upload(int id,const Mesh& m,UINT glass=0){
        auto n=UINT(m.data.size());
        mesh[id]={buffer(n*sizeof(Vertex),D3D11_BIND_VERTEX_BUFFER,m.data.data()),n-glass,glass};
    }
    Target target(int width,int height,DXGI_FORMAT fmt,int n=1){
        bool z=fmt==DXGI_FORMAT_D32_FLOAT;
        Target t;D3D11_TEXTURE2D_DESC d{};
        d.Width=width;d.Height=height;d.MipLevels=d.ArraySize=1;d.SampleDesc.Count=n;
        d.Format=z?DXGI_FORMAT_R32_TYPELESS:fmt;
        d.BindFlags=(z?D3D11_BIND_DEPTH_STENCIL:D3D11_BIND_RENDER_TARGET)|(n==1?D3D11_BIND_SHADER_RESOURCE:0);
        check(device->CreateTexture2D(&d,nullptr,&t.texture),"Tekstura");
        if(z){
            D3D11_DEPTH_STENCIL_VIEW_DESC v{};v.Format=fmt;
            v.ViewDimension=n==1?D3D11_DSV_DIMENSION_TEXTURE2D:D3D11_DSV_DIMENSION_TEXTURE2DMS;
            check(device->CreateDepthStencilView(t.texture.Get(),&v,&t.depth),"Bufor głębokości");
        }else check(device->CreateRenderTargetView(t.texture.Get(),nullptr,&t.color),"Obraz Direct3D");
        if(n==1){
            D3D11_SHADER_RESOURCE_VIEW_DESC s{};
            s.Format=z?DXGI_FORMAT_R32_FLOAT:fmt;s.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;s.Texture2D.MipLevels=1;
            check(device->CreateShaderResourceView(t.texture.Get(),&s,&t.resource),"Tekstura shadera");
        }
        return t;
    }
    void fonts(){
        BITMAPINFO b{};auto& hdr=b.bmiHeader;
        hdr.biSize=sizeof(hdr);hdr.biWidth=UI::W;hdr.biHeight=-UI::H;hdr.biPlanes=1;hdr.biBitCount=32;
        HDC dc=CreateCompatibleDC(nullptr);void* pixels=nullptr;
        HBITMAP image=CreateDIBSection(dc,&b,DIB_RGB_COLORS,&pixels,nullptr,0);
        if(!image||!dc)throw runtime_error("Brak bitmapy czcionki");
        auto old=SelectObject(dc,image);memset(pixels,0,UI::W*UI::H*4);
        SetTextColor(dc,RGB(255,255,255));SetBkMode(dc,TRANSPARENT);SetTextAlign(dc,TA_LEFT|TA_BASELINE);
        for(int i=0;i<2;i++){
            HFONT font=CreateFontW(-64,0,0,0,i?900:600,i,0,0,DEFAULT_CHARSET,OUT_TT_PRECIS,
                CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,i?L"Arial Black":L"Segoe UI");
            auto prev=SelectObject(dc,font);
            for(wchar_t c=32;c<384;c++){
                int j=i*352+c-32;
                SIZE extent{};GetTextExtentPoint32W(dc,&c,1,&extent);
                ui.advances[j]=float(extent.cx);
                TextOutW(dc,(j%UI::columns)*UI::cell+9,(j/UI::columns)*UI::cell+70,&c,1);
            }
            SelectObject(dc,prev);DeleteObject(font);
        }
        GdiFlush();vector<uint8_t> alpha(UI::W*UI::H);
        for(size_t j=0;j<alpha.size();j++)alpha[j]=static_cast<uint8_t*>(pixels)[j*4];
        SelectObject(dc,old);DeleteObject(image);DeleteDC(dc);
        atlas=target(UI::W,UI::H,DXGI_FORMAT_R8_UNORM);
        ctx->UpdateSubresource(atlas.texture.Get(),0,nullptr,alpha.data(),UI::W,0);
    }
    void shaders(){
        auto compile=[](const char* entry,const char* stage){
            ComPtr<ID3DBlob> code,msg;
            HRESULT hr=D3DCompileFromFile(L"palm.hlsl",nullptr,nullptr,entry,stage,D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&code,&msg);
            if(FAILED(hr)&&msg)throw runtime_error((char*)msg->GetBufferPointer());
            check(hr,entry);return code;
        };
        auto vs=[&](VS& out,const char* entry,Layout* layout=nullptr,initializer_list<D3D11_INPUT_ELEMENT_DESC> fields={}){
            auto code=compile(entry,"vs_5_0");auto p=code->GetBufferPointer();auto n=code->GetBufferSize();
            check(device->CreateVertexShader(p,n,nullptr,&out),entry);
            if(layout)check(device->CreateInputLayout(fields.begin(),UINT(fields.size()),p,n,layout->GetAddressOf()),entry);
        };
        auto ps=[&](PS& out,const char* entry){
            auto code=compile(entry,"ps_5_0");
            check(device->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&out),entry);
        };
        vs(worldVert,"worldVert",&shapeLayout,{
            {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0},{"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12},
            {"COLOR",0,DXGI_FORMAT_R32_UINT,0,24},{"TEXCOORD",0,DXGI_FORMAT_R32_UINT,0,28}});
        vs(uiVert,"uiVert",&uiLayout,{
            {"POSITION",0,DXGI_FORMAT_R32G32_FLOAT,0,0},{"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,8},
            {"COLOR",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,16}});
        vs(screen,"screen");vs(depthVert,"depthVert");
        ps(sky,"background");ps(solid,"lit");ps(extract,"extractGlow");ps(bloom,"post");ps(overlay,"uiFrag");
    }
    explicit Renderer(HWND window){
        DXGI_SWAP_CHAIN_DESC sc{};
        sc.BufferDesc.Format=Display;sc.SampleDesc.Count=1;sc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sc.BufferCount=2;sc.OutputWindow=window;sc.Windowed=TRUE;sc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;
        D3D_FEATURE_LEVEL level=D3D_FEATURE_LEVEL_11_0;
        auto create=[&](D3D_DRIVER_TYPE type){
            return D3D11CreateDeviceAndSwapChain(nullptr,type,nullptr,0,&level,1,D3D11_SDK_VERSION,
                window?&sc:nullptr,window?swapChain.ReleaseAndGetAddressOf():nullptr,
                device.ReleaseAndGetAddressOf(),nullptr,ctx.ReleaseAndGetAddressOf());
        };
        bool software=!window||FAILED(create(D3D_DRIVER_TYPE_HARDWARE));
        if(software){
            check(create(D3D_DRIVER_TYPE_WARP),"Wymagany Direct3D 11");
            shadowSize=1024;
        }else{
            UINT a=0,b=0;device->CheckMultisampleQualityLevels(HDR,2,&a);
            device->CheckMultisampleQualityLevels(DXGI_FORMAT_D32_FLOAT,2,&b);if(a&&b)samples=2;
        }
        if(window){
            ComPtr<IDXGIFactory> factory;
            check(swapChain->GetParent(IID_PPV_ARGS(&factory)),"DXGI");
            factory->MakeWindowAssociation(window,DXGI_MWA_NO_ALT_ENTER);
        }
        shaders();fonts();
        D3D11_DEPTH_STENCIL_DESC ds{};ds.DepthEnable=TRUE;ds.DepthFunc=D3D11_COMPARISON_LESS_EQUAL;
        ds.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ALL;
        check(device->CreateDepthStencilState(&ds,&write),"Zapis głębokości");
        ds.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;
        check(device->CreateDepthStencilState(&ds,&read),"Odczyt głębokości");
        ds.DepthEnable=FALSE;check(device->CreateDepthStencilState(&ds,&off),"Tryb 2D");
        D3D11_BLEND_DESC bs{};auto& layer=bs.RenderTarget[0];layer.BlendEnable=TRUE;
        layer.SrcBlend=D3D11_BLEND_SRC_ALPHA;layer.DestBlend=layer.DestBlendAlpha=D3D11_BLEND_INV_SRC_ALPHA;
        layer.SrcBlendAlpha=D3D11_BLEND_ONE;layer.BlendOp=layer.BlendOpAlpha=D3D11_BLEND_OP_ADD;
        layer.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
        check(device->CreateBlendState(&bs,&blend),"Przezroczystość");
        D3D11_RASTERIZER_DESC rs{};rs.FillMode=D3D11_FILL_SOLID;rs.CullMode=D3D11_CULL_NONE;
        rs.DepthClipEnable=TRUE;rs.MultisampleEnable=samples>1;
        check(device->CreateRasterizerState(&rs,&raster),"Rasteryzacja");
        rs.SlopeScaledDepthBias=1.55f;rs.DepthBias=160;
        check(device->CreateRasterizerState(&rs,&biased),"Cienie");
        D3D11_SAMPLER_DESC sm{};sm.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        sm.AddressU=sm.AddressV=sm.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
        sm.MaxLOD=D3D11_FLOAT32_MAX;sm.MaxAnisotropy=1;sm.ComparisonFunc=D3D11_COMPARISON_NEVER;
        check(device->CreateSamplerState(&sm,&linearSampler),"Próbkowanie");
        sm.Filter=D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;sm.ComparisonFunc=D3D11_COMPARISON_LESS_EQUAL;
        check(device->CreateSamplerState(&sm,&compareSampler),"Próbkowanie cieni");
        light=target(shadowSize,shadowSize,DXGI_FORMAT_D32_FLOAT);
        frame=buffer(sizeof(Frame),D3D11_BIND_CONSTANT_BUFFER);
        instance=buffer(sizeof(Instance),D3D11_BIND_CONSTANT_BUFFER);
        int i=0;
        for(auto name:{"wagon","corolla","chili","bus","wheel"}){
            string path=string("assets/")+name+".mesh";ifstream f(path,ios::binary);
            unsigned n[2]={};f.read((char*)n,8);Mesh m;
            if(!f||n[0]>1000000||n[1]>1000000||!n[0])throw runtime_error(path);
            m.data.resize(n[0]+n[1]);f.read((char*)m.data.data(),m.data.size()*sizeof(Vertex));
            if(!f)throw runtime_error(path);upload(i++,m,n[1]);
        }
        for(i=Crate;i<Count;i++)upload(i,prop(Model(i)));
        ComPtr<IWICImagingFactory> factory;
        check(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)),"WIC");
        int slot=0;
        for(auto file:{L"host.png",L"fox.png",L"mc.png",L"sam.png",L"papa.png"}){
            ComPtr<IWICBitmapDecoder> decoder;
            ComPtr<IWICBitmapFrameDecode> source;
            ComPtr<IWICFormatConverter> rgba;
            auto path=fs::path("assets")/file;
            check(factory->CreateDecoderFromFilename(path.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnLoad,&decoder),"PNG");
            check(decoder->GetFrame(0,&source),"Portret");
            check(factory->CreateFormatConverter(&rgba),"RGBA");
            check(rgba->Initialize(source.Get(),GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom),"RGBA");
            UINT width,height;
            check(rgba->GetSize(&width,&height),"Rozmiar");
            vector<BYTE> pixels(width*height*4);
            check(rgba->CopyPixels(nullptr,width*4,UINT(pixels.size()),pixels.data()),"Portret");
            auto& face=faces[slot++];
            face=target(width,height,Display);
            ctx->UpdateSubresource(face.texture.Get(),0,nullptr,pixels.data(),width*4,0);
        }
    }
    void resize(int width,int height){
        if(w==width&&h==height)return;
        w=width;h=height;
        ctx->ClearState();display={};
        if(swapChain){
            check(swapChain->ResizeBuffers(0,w,h,DXGI_FORMAT_UNKNOWN,0),"Zmiana rozmiaru okna");
            check(swapChain->GetBuffer(0,IID_PPV_ARGS(&display.texture)),"Bufor ekranu");
            check(device->CreateRenderTargetView(display.texture.Get(),nullptr,&display.color),"Ekran");
        }else display=target(w,h,Display);
        depth=target(w,h,DXGI_FORMAT_D32_FLOAT,samples);scene=target(w,h,HDR);
        if(samples>1)ms=target(w,h,HDR,samples);
        glow=target(max(1,w/5),max(1,h/5),HDR);
    }
    void pass(Target* color,Target* z,int width,int height){
        ID3D11ShaderResourceView* empty[3]={};ctx->PSSetShaderResources(0,3,empty);
        ctx->OMSetRenderTargets(color?1:0,color?color->color.GetAddressOf():nullptr,z?z->depth.Get():nullptr);
        if(z)ctx->ClearDepthStencilView(z->depth.Get(),D3D11_CLEAR_DEPTH,1,0);
        D3D11_VIEWPORT viewport{0,0,float(width),float(height),0,1};ctx->RSSetViewports(1,&viewport);
        ctx->OMSetBlendState(nullptr,nullptr,~0u);ctx->OMSetDepthStencilState(off.Get(),0);
    }
    void fullscreen(PS& shader){
        ctx->IASetInputLayout(nullptr);ctx->VSSetShader(screen.Get(),nullptr,0);
        ctx->PSSetShader(shader.Get(),nullptr,0);ctx->Draw(3,0);
    }
    void models(int passIndex){
        bool shadows=passIndex==0,glass=passIndex==2;
        ctx->IASetInputLayout(shapeLayout.Get());ctx->VSSetShader(shadows?depthVert.Get():worldVert.Get(),nullptr,0);
        ctx->PSSetShader(shadows?nullptr:solid.Get(),nullptr,0);
        ctx->OMSetDepthStencilState(glass?read.Get():write.Get(),0);
        ctx->OMSetBlendState(shadows?nullptr:blend.Get(),nullptr,~0u);
        UINT stride=sizeof(Vertex),offset=0;
        for(auto& d:view.list){
            auto& m=mesh[d.model];
            if((glass&&!m.glass)||(shadows&&(d.model==Shade||d.model==Shard)))continue;
            Instance obj={d.pose,vec(rgb(d.color),float(d.rim))};
            update(instance.Get(),&obj,sizeof(obj));
            ctx->IASetVertexBuffers(0,1,m.vertices.GetAddressOf(),&stride,&offset);
            ctx->Draw(glass?m.glass:m.solid,glass?m.solid:0);
        }
    }
    void draw(Game& g,int width,int height){
        resize(width,height);
        int id=g.mode==Garage?-1:g.finale()?9:g.map;
        if(map!=id||heist!=g.chase()){
            map=id;heist=g.chase();Mesh env;env.scenery(g,id);upload(World,env);
        }
        view.compose(g);ui.draw(g,w,h);
        Frame f=camera(view,g,float(w)/h,map);
        update(frame.Get(),&f,sizeof f);
        ID3D11Buffer* cb[]={frame.Get(),instance.Get()};ctx->VSSetConstantBuffers(0,2,cb);ctx->PSSetConstantBuffers(0,1,cb);
        ID3D11SamplerState* samplers[]={linearSampler.Get(),compareSampler.Get()};
        ctx->PSSetSamplers(0,2,samplers);
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        pass(nullptr,&light,shadowSize,shadowSize);ctx->RSSetState(biased.Get());models(0);
        pass(samples>1?&ms:&scene,&depth,w,h);ctx->RSSetState(raster.Get());fullscreen(sky);
        ctx->PSSetShaderResources(2,1,light.resource.GetAddressOf());
        for(int i=0;i<5;i++)ctx->PSSetShaderResources(3+i,1,faces[i].resource.GetAddressOf());
        models(1);models(2);
        pass(&glow,nullptr,max(1,w/5),max(1,h/5));
        if(samples>1)ctx->ResolveSubresource(scene.texture.Get(),0,ms.texture.Get(),0,HDR);
        ctx->PSSetShaderResources(0,1,scene.resource.GetAddressOf());fullscreen(extract);
        pass(&display,nullptr,w,h);
        ID3D11ShaderResourceView* inputs[]={scene.resource.Get(),glow.resource.Get()};
        ctx->PSSetShaderResources(0,2,inputs);fullscreen(bloom);
        if(!ui.verts.empty()){
            UINT stride=sizeof(Glyph),offset=0,bytes=UINT(ui.verts.size())*stride;
            if(bytes>letterCapacity){letterCapacity=bytes*2;letters=buffer(letterCapacity,D3D11_BIND_VERTEX_BUFFER);}
            update(letters.Get(),ui.verts.data(),bytes);
            ctx->IASetVertexBuffers(0,1,letters.GetAddressOf(),&stride,&offset);
            ctx->IASetInputLayout(uiLayout.Get());ctx->VSSetShader(uiVert.Get(),nullptr,0);
            ctx->PSSetShader(overlay.Get(),nullptr,0);
            ctx->PSSetShaderResources(0,1,atlas.resource.GetAddressOf());
            ctx->OMSetBlendState(blend.Get(),nullptr,~0u);ctx->Draw(UINT(ui.verts.size()),0);
        }
        if(swapChain)check(swapChain->Present(g.sync?1:0,0),"Wyświetlanie klatki");
    }
    void capture(Game& g,string name,int width=960,int height=540){
        draw(g,width,height);
        D3D11_TEXTURE2D_DESC desc{};display.texture->GetDesc(&desc);
        desc.BindFlags=0;desc.Usage=D3D11_USAGE_STAGING;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        ComPtr<ID3D11Texture2D> staging;
        check(device->CreateTexture2D(&desc,nullptr,&staging),"Kopia obrazu");
        ctx->CopyResource(staging.Get(),display.texture.Get());
        D3D11_MAPPED_SUBRESOURCE data;
        check(ctx->Map(staging.Get(),0,D3D11_MAP_READ,0,&data),"Odczyt obrazu");
        vector<BYTE> pixels(w*h*4);
        for(int y=0;y<h;y++)memcpy(&pixels[y*w*4],(BYTE*)data.pData+y*data.RowPitch,w*4);
        ctx->Unmap(staging.Get(),0);
        for(size_t i=0;i<pixels.size();i+=4){swap(pixels[i],pixels[i+2]);pixels[i+3]=255;}
        ComPtr<IWICImagingFactory> factory;ComPtr<IWICStream> stream;ComPtr<IWICBitmapEncoder> encoder;
        ComPtr<IWICBitmapFrameEncode> png;
        check(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)),"WIC");
        check(factory->CreateStream(&stream),"Plik PNG");
        check(stream->InitializeFromFilename(fs::path("build/"+name+".png").c_str(),GENERIC_WRITE),"Plik PNG");
        check(factory->CreateEncoder(GUID_ContainerFormatPng,nullptr,&encoder),"PNG");
        check(encoder->Initialize(stream.Get(),WICBitmapEncoderNoCache),"PNG");
        check(encoder->CreateNewFrame(&png,nullptr),"PNG");check(png->Initialize(nullptr),"PNG");
        check(png->SetSize(w,h),"Rozmiar PNG");auto fmt=GUID_WICPixelFormat32bppBGRA;
        check(png->SetPixelFormat(&fmt),"Format PNG");check(png->WritePixels(h,w*4,UINT(pixels.size()),pixels.data()),"Zapis PNG");
        check(png->Commit(),"Klatka PNG");check(encoder->Commit(),"Koniec PNG");
    }
};
