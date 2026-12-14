// Linear surface data. Each pair of layers shares one periodic height field.
struct Materials {
    Texture photos[5],tiles,weather;
    static float grain(unsigned x,unsigned y){
        unsigned h=x*374761393u+y*668265263u+12345u;
        h=(h^(h>>13))*1274126177u;
        return float(h^(h>>16))/4294967296.f;
    }
    void load(id<MTLDevice> device,id<MTLCommandQueue> queue){
        auto loader=[[MTKTextureLoader alloc] initWithDevice:device];
        NSArray *names=@[@"host",@"fox",@"mc",@"sam",@"papa"];
        for(int i=0;i<5;i++){
            NSError *err=nil;
            auto path=resource([NSString stringWithFormat:@"assets/%@.png",names[i]]);
            photos[i]=[loader newTextureWithContentsOfURL:[NSURL fileURLWithPath:path]
                options:@{MTKTextureLoaderOptionSRGB:@NO,MTKTextureLoaderOptionGenerateMipmaps:@YES} error:&err];
            if(!photos[i])throw runtime_error(err.localizedDescription.UTF8String);
        }
        // Atlas quadrants are independent scans. Trim the join before filtering.
        constexpr int S=512, layers=16;
        auto d=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatRGBA8Unorm width:S height:S mipmapped:YES];
        d.textureType=MTLTextureType2DArray;d.arrayLength=layers*2+4;d.usage=MTLTextureUsageShaderRead;
        d.storageMode=MTLStorageModeShared;
        tiles=[device newTextureWithDescriptor:d];
        vector<float> heights(S*S);
        vector<unsigned char> data(4*S*S),source(4*S*S);
        auto byte=[](float v){return (unsigned char)(std::clamp(v,0.f,1.f)*255+.5f);};
        auto at=[&](int x,int y)->float&{return heights[clamp(x,0,S-1)+S*clamp(y,0,S-1)];};
        auto space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        auto ctx=CGBitmapContextCreate(source.data(),S,S,8,4*S,space,CGBitmapInfo(kCGImageAlphaPremultipliedLast)|kCGBitmapByteOrder32Big);
        CGColorSpaceRelease(space);
        CGContextSetInterpolationQuality(ctx,kCGInterpolationHigh);
        int layer=0;
        for(NSString *file in @[@"terrain",@"trim",@"islands",@"details",@"towers"]){
            auto path=resource([NSString stringWithFormat:@"assets/%@.png",file]);
            auto image=[[NSImage alloc] initWithContentsOfFile:path];
            CGImageRef atlas=[image CGImageForProposedRect:nullptr context:nil hints:nil];
            if(!atlas){CGContextRelease(ctx);throw runtime_error(path.UTF8String);}
            int w=CGImageGetWidth(atlas)/2,h=CGImageGetHeight(atlas)/2;
            for(int quadrant=0;quadrant<4;quadrant++,layer++){
                auto tile=CGImageCreateWithImageInRect(atlas,CGRectMake((quadrant%2)*w+9,(quadrant/2)*h+9,w-18,h-18));
                CGContextDrawImage(ctx,CGRectMake(0,0,S,S),tile);CGImageRelease(tile);
                if(layer>=layers){
                    [tiles replaceRegion:MTLRegionMake2D(0,0,S,S) mipmapLevel:0 slice:layer+layers withBytes:source.data() bytesPerRow:S*4 bytesPerImage:S*S*4];
                    continue;
                }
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
                [tiles replaceRegion:MTLRegionMake2D(0,0,S,S) mipmapLevel:0 slice:layer+layers withBytes:data.data() bytesPerRow:S*4 bytesPerImage:S*S*4];
                for(int y=0;y<S;y++)for(int x=0;x<S;x++){
                    auto q=data.data()+4*(x+y*S);
                    q[0]=byte(.5f+.68f*(at(x-1,y)-at(x+1,y)));
                    q[1]=byte(.5f+.68f*(at(x,y-1)-at(x,y+1)));
                    q[2]=byte(at(x,y));q[3]=byte(rough[layer]+.38f*(.5f-at(x,y)));
                }
                [tiles replaceRegion:MTLRegionMake2D(0,0,S,S) mipmapLevel:0 slice:layer withBytes:data.data() bytesPerRow:S*4 bytesPerImage:S*S*4];
            }
        }
        CGContextRelease(ctx);
        auto volume=[MTLTextureDescriptor new];
        volume.textureType=MTLTextureType3D;volume.pixelFormat=MTLPixelFormatR8Unorm;
        volume.width=volume.height=volume.depth=64;volume.storageMode=MTLStorageModeShared;
        weather=[device newTextureWithDescriptor:volume];
        for(unsigned i=0;i<64*64*64;i++)data[i]=byte(grain(i,172));
        [weather replaceRegion:MTLRegionMake3D(0,0,0,64,64,64) mipmapLevel:0 slice:0 withBytes:data.data() bytesPerRow:64 bytesPerImage:4096];
        auto cb=[queue commandBuffer];auto blit=[cb blitCommandEncoder];
        [blit generateMipmapsForTexture:tiles];[blit endEncoding];[cb commit];
    }
    void bind(Encoder e){
        for(int i=0;i<5;i++)[e setFragmentTexture:photos[i] atIndex:(i<3?i+2:i+4)];
        [e setFragmentTexture:tiles atIndex:5];[e setFragmentTexture:weather atIndex:6];
    }
};
