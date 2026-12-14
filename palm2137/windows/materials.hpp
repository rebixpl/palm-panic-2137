// Included inside Renderer. Match the Metal material array layout.
    static float grain(unsigned x,unsigned y){
        unsigned h=x*374761393u+y*668265263u+12345u;
        h=(h^(h>>13))*1274126177u;
        return float(h^(h>>16))/4294967296.f;
    }
    void loadMaterials(IWICImagingFactory* factory){
        constexpr int S=512,layers=16;
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width=desc.Height=S;desc.MipLevels=10;desc.ArraySize=36;
        desc.Format=Display;desc.SampleDesc.Count=1;
        desc.BindFlags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET;
        desc.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
        ComPtr<ID3D11Texture2D> tiles;
        check(device->CreateTexture2D(&desc,nullptr,&tiles),"Texture array");
        check(device->CreateShaderResourceView(tiles.Get(),nullptr,&maps),"Materials");
        auto put=[&](int layer,const BYTE* data){
            ctx->UpdateSubresource(tiles.Get(),D3D11CalcSubresource(0,layer,desc.MipLevels),nullptr,data,S*4,0);
        };
        vector<float> heights(S*S);
        vector<unsigned char> data(4*S*S),source(4*S*S);
        auto byte=[](float v){return (unsigned char)(std::clamp(v,0.f,1.f)*255+.5f);};
        auto at=[&](int x,int y)->float&{return heights[clamp(x,0,S-1)+S*clamp(y,0,S-1)];};
        int layer=0;
        for(auto name:{L"terrain.png",L"trim.png",L"islands.png",L"details.png",L"towers.png"}){
            auto path=fs::path("assets")/name;
            ComPtr<IWICBitmapDecoder> decoder;
            ComPtr<IWICBitmapFrameDecode> frame;
            check(factory->CreateDecoderFromFilename(path.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnLoad,&decoder),"Atlas");
            check(decoder->GetFrame(0,&frame),"Atlas frame");
            UINT width,height;check(frame->GetSize(&width,&height),"Atlas size");
            int w=width/2,h=height/2;
            for(int quadrant=0;quadrant<4;quadrant++,layer++){
                ComPtr<IWICBitmapClipper> crop;
                ComPtr<IWICBitmapScaler> scale;
                ComPtr<IWICFormatConverter> rgba;
                WICRect rect={quadrant%2*w+9,quadrant/2*h+9,w-18,h-18};
                check(factory->CreateBitmapClipper(&crop),"Clipper");
                check(crop->Initialize(frame.Get(),&rect),"Atlas crop");
                check(factory->CreateBitmapScaler(&scale),"Scaler");
                check(scale->Initialize(crop.Get(),S,S,WICBitmapInterpolationModeFant),"Scale");
                check(factory->CreateFormatConverter(&rgba),"RGBA");
                check(rgba->Initialize(scale.Get(),GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom),"Atlas format");
                check(rgba->CopyPixels(nullptr,S*4,UINT(source.size()),source.data()),"Atlas pixels");
                if(layer>=layers){put(layer+layers,source.data());continue;}
                float mean[3]={};
                for(int i=0;i<S*S;i++)for(int k=0;k<3;k++)mean[k]+=source[i*4+k]/float(S*S);
                // Keep the art-directed paint tint. Preserve local hue and luminance.
                constexpr float strength[]={.78,.95,.94,.71,.75,.66,.72,.44,.92,.6,.87,.61,.7,.42,.55,.72};
                constexpr float rough[]={.77,.82,.86,.81,.52,.71,.64,.21,.76,.83,.88,.51,.29,.12,.59,.56};
                for(int i=0;i<S*S;i++){
                    float luma=0;
                    for(int k=0;k<3;k++){
                        float ratio=source[i*4+k]/max(1.f,mean[k]);
                        data[i*4+k]=byte(.5f+.5f*strength[layer]*(ratio-1));
                        luma+=ratio/3;
                    }
                    heights[i]=clamp(.5f+(luma-1)*.84f,0.f,1.f);
                    data[i*4+3]=byte(1-.38f*max(0.f,.44f-heights[i]));
                }
                put(layer+layers,data.data());
                for(int y=0;y<S;y++)for(int x=0;x<S;x++){
                    auto q=data.data()+4*(x+y*S);
                    q[0]=byte(.5f+.68f*(at(x-1,y)-at(x+1,y)));
                    q[1]=byte(.5f+.68f*(at(x,y-1)-at(x,y+1)));
                    q[2]=byte(at(x,y));q[3]=byte(rough[layer]+.38f*(.5f-at(x,y)));
                }
                put(layer,data.data());
            }
        }
        ctx->GenerateMips(maps.Get());
        D3D11_TEXTURE3D_DESC cloud{};
        cloud.Width=cloud.Height=cloud.Depth=64;cloud.MipLevels=1;
        cloud.Format=DXGI_FORMAT_R8_UNORM;cloud.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        for(unsigned i=0;i<64*64*64;i++)data[i]=byte(grain(i,172));
        ComPtr<ID3D11Texture3D> weather;
        D3D11_SUBRESOURCE_DATA bytes{data.data(),64,4096};
        check(device->CreateTexture3D(&cloud,&bytes,&weather),"Clouds");
        check(device->CreateShaderResourceView(weather.Get(),nullptr,&volume),"Cloud volume");
    }
