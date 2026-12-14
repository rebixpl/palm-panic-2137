#import <MetalKit/MetalKit.h>
#import <Cocoa/Cocoa.h>
#import <Metal/Metal.h>
#import <QuartzCore/QuartzCore.h>
#import <CoreText/CoreText.h>
#include "geometry.hpp"
#include "ui.hpp"
#include <fstream>
#include <stdexcept>
using Texture=id<MTLTexture>;
using Pipeline=id<MTLRenderPipelineState>;
using Encoder=id<MTLRenderCommandEncoder>;
constexpr auto HDR=MTLPixelFormatRGBA16Float, Display=MTLPixelFormatBGRA8Unorm, Depth=MTLPixelFormatDepth32Float;
struct Frame {M vp,light,inv;V4 eye,sun,info,wake,headlamps,shutter;};
struct Instance {M model;V4 paint;unsigned surface;};
struct GPUModel {id<MTLBuffer> data;unsigned solid=0,glass=0;};
static M look(V eye,V at){
    V z=norm(eye-at),x=norm(cross3(up,z)),y=cross3(z,x);
    return simd_inverse(basis(x,y,z,eye));
}
static M perspective(float aspect,float fov,float farClip=720.f){
    float y=1/tanf(PiF*fov/360)*min(1.f,aspect*9/16),z=farClip/(.115f-farClip);
    return simd_matrix(V4{y/aspect,0,0,0},V4{0,y,0,0},V4{0,0,z,-1},V4{0,0,z*.115f,0});
}
static NSString* resource(NSString* relative){return [NSBundle.mainBundle.resourcePath stringByAppendingPathComponent:relative];}
#include "materials.hpp"
struct Renderer {
    Materials materials;
    id<MTLDevice> device=MTLCreateSystemDefaultDevice();
    id<MTLCommandQueue> queue=[device newCommandQueue];
    id<MTLLibrary> lib;
    id<MTLDepthStencilState> write,read;
    Pipeline solid,shadow,sky,extract,bloom,overlay,rearSolid,rearSky;
    Texture atlas,depth,resolvedDepth,ms,scene,light,glow,mirror,mirrorDepth;
    // Four horizontal views. Above the capture cone the shader uses the sky.
    static constexpr int faceSize=256;
    Texture surroundings,previous,probeDepth;
    bool blendProbe=false;
    int probeMap=-99;
    V probeCenter={};
    GPUModel mesh[Count];
    UI ui;Scene view;
    bool heist=false;
    int map=-99,w=0,h=0;
    int samples=[device supportsTextureSampleCount:2]?2:1;
    Pipeline pipe(NSString* vert,NSString* frag,MTLPixelFormat fmt,bool hasDepth=false,int n=1,bool blend=false){
        auto p=[MTLRenderPipelineDescriptor new];
        p.vertexFunction=[lib newFunctionWithName:vert];
        if(frag)p.fragmentFunction=[lib newFunctionWithName:frag];
        auto a=p.colorAttachments[0];a.pixelFormat=fmt;p.rasterSampleCount=n;
        if(hasDepth)p.depthAttachmentPixelFormat=Depth;
        if(blend){
            a.blendingEnabled=YES;a.sourceRGBBlendFactor=MTLBlendFactorSourceAlpha;
            a.destinationRGBBlendFactor=MTLBlendFactorOneMinusSourceAlpha;
            a.sourceAlphaBlendFactor=MTLBlendFactorOne;
            a.destinationAlphaBlendFactor=MTLBlendFactorOneMinusSourceAlpha;
        }
        NSError* error=nil;auto out=[device newRenderPipelineStateWithDescriptor:p error:&error];
        if(!out)throw runtime_error(error.localizedDescription.UTF8String);
        return out;
    }
    Texture tex(int x,int y,MTLPixelFormat fmt,int num=1,bool shared=false){
        auto p=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:fmt width:x height:y mipmapped:NO];
        p.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;
        p.storageMode=shared?MTLStorageModeShared:MTLStorageModePrivate;
        if(num>1){p.textureType=MTLTextureType2DMultisample;p.sampleCount=num;p.usage=MTLTextureUsageRenderTarget;}
        auto t=[device newTextureWithDescriptor:p];if(!t)throw runtime_error("Brak tekstury Metal");return t;
    }
    void fonts(){
        int width=UI::W,height=UI::H;
        vector<uint8_t> pixels(width*height);
        auto ctx=CGBitmapContextCreate(pixels.data(),width,height,8,width,nullptr,kCGImageAlphaOnly);
        CGContextSetGrayFillColor(ctx,1,1);
        for(int i=0;i<2;i++){
            auto font=CTFontCreateWithName(i?CFSTR("AvenirNext-HeavyItalic"):CFSTR("AvenirNext-DemiBold"),64,nullptr);
            for(UniChar c=32;c<384;c++){
                CGGlyph glyph;int j=i*352+c-32;
                CTFontGetGlyphsForCharacters(font,&c,&glyph,1);
                CGPoint p=CGPointMake((j%UI::columns)*UI::cell+9,height-70-(j/UI::columns)*UI::cell);
                CTFontDrawGlyphs(font,&glyph,&p,1,ctx);
                ui.advances[j]=CTFontGetAdvancesForGlyphs(font,kCTFontOrientationHorizontal,&glyph,nullptr,1);
            }
            CFRelease(font);
        }
        CGContextRelease(ctx);
        atlas=tex(width,height,MTLPixelFormatR8Unorm,1,true);
        [atlas replaceRegion:MTLRegionMake2D(0,0,width,height) mipmapLevel:0 withBytes:pixels.data() bytesPerRow:width];
    }
    void upload(int i,const Mesh& m,unsigned glass=0){
        auto& dst=mesh[i];
        dst.data=[device newBufferWithBytes:m.data.data() length:m.data.size()*sizeof(Vertex) options:MTLResourceStorageModeShared];
        dst.solid=m.data.size()-glass;dst.glass=glass;
    }
    Renderer(){
        if(!device)throw runtime_error("Metal niedostępny");
        NSError* err=nil;
        auto src=[NSString stringWithContentsOfFile:resource(@"palm.metal") encoding:NSUTF8StringEncoding error:&err];
        if(src)lib=[device newLibraryWithSource:src options:nil error:&err];
        if(!lib)throw runtime_error(err.localizedDescription.UTF8String);
        solid=pipe(@"worldVert",@"lit",HDR,true,samples,true);
        sky=pipe(@"screen",@"background",HDR,true,samples);
        rearSolid=pipe(@"worldVert",@"lit",HDR,true,1,true);
        rearSky=pipe(@"screen",@"background",HDR,true);
        mirror=tex(512,144,HDR);mirrorDepth=tex(512,144,Depth);
        surroundings=tex(faceSize*2,faceSize*2,HDR);
        previous=tex(faceSize*2,faceSize*2,HDR);
        probeDepth=tex(faceSize*2,faceSize*2,Depth);
        shadow=pipe(@"depthVert",nil,MTLPixelFormatInvalid,true);
        extract=pipe(@"screen",@"extractGlow",HDR);
        bloom=pipe(@"screen",@"post",Display);
        overlay=pipe(@"uiVert",@"uiFrag",Display,false,1,true);
        auto ds=[MTLDepthStencilDescriptor new];ds.depthCompareFunction=MTLCompareFunctionLessEqual;
        ds.depthWriteEnabled=YES;write=[device newDepthStencilStateWithDescriptor:ds];
        ds.depthWriteEnabled=NO;read=[device newDepthStencilStateWithDescriptor:ds];
        light=tex(2048,2048,Depth);
        fonts();materials.load(device,queue);
        NSArray* names=@[@"wagon",@"corolla",@"chili",@"bus",@"wheel"];
        for(int i=0;i<5;i++){
            auto path=resource([NSString stringWithFormat:@"assets/%@.mesh",names[i]]);
            ifstream f(path.fileSystemRepresentation,ios::binary);unsigned n[2]={};
            f.read((char*)n,8);Mesh m;
            if(!f||n[0]>1000000||n[1]>1000000||!n[0])throw runtime_error(path.UTF8String);
            m.data.resize(n[0]+n[1]);f.read((char*)m.data.data(),m.data.size()*sizeof(Vertex));
            if(!f)throw runtime_error(path.UTF8String);
            upload(i,m,n[1]);
        }
        for(int i=Crate;i<Count;i++)upload(i,prop(Model(i),resource(@"assets").fileSystemRepresentation));
    }
    void models(Encoder e,int pass,bool rear=false,bool probe=false){
        for(const auto& d:view.list){
            if(probe&&d.model!=World&&d.model!=Ferris&&!(d.model>=Hotel&&d.model<=Coconut))continue;
            if((rear||pass==0)&&(d.model>=Dash0||d.model==Needle))continue;
            auto& m=mesh[d.model];
            if((pass==1&&d.model==Shade)||(pass==2&&!m.glass&&d.model!=Shade)||(pass==0&&(d.model==Shade||d.model==Shard)))continue;
            Instance obj={d.pose,vec(rgb(d.color),float(d.rim)),
                d.model==Wheel?5u:d.model==Jumbo?18u:d.model==Deck?12u:d.model>=Dash0?6u:
                (d.model>=Dancer&&d.model<=Stride)||d.model==Cabin||d.model==Sam||d.model==Papa?9u:1u};
            [e setVertexBuffer:m.data offset:0 atIndex:0];[e setVertexBytes:&obj length:sizeof obj atIndex:2];
            [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:pass==2&&d.model!=Shade?m.solid:0 vertexCount:pass==2&&d.model!=Shade?m.glass:m.solid];
        }
    }
    static MTLRenderPassDescriptor* pass(Texture target,Texture z=nil,Texture resolve=nil){
        auto p=[MTLRenderPassDescriptor renderPassDescriptor];
        if(target){
            auto c=p.colorAttachments[0];c.texture=target;c.loadAction=MTLLoadActionDontCare;
            c.storeAction=resolve?MTLStoreActionMultisampleResolve:MTLStoreActionStore;
            c.resolveTexture=resolve;
        }
        if(z){
            auto a=p.depthAttachment;a.texture=z;a.clearDepth=1;a.loadAction=MTLLoadActionClear;
            a.storeAction=target?MTLStoreActionDontCare:MTLStoreActionStore;
        }
        return p;
    }
    void captureSurroundings(id<MTLCommandBuffer> cb,Frame frame,V center){
        auto desc=pass(surroundings,probeDepth);
        desc.colorAttachments[0].loadAction=MTLLoadActionClear;
        desc.colorAttachments[0].clearColor=MTLClearColorMake(0,0,0,0);
        Encoder e=[cb renderCommandEncoderWithDescriptor:desc];
        [e setRenderPipelineState:rearSolid];[e setDepthStencilState:write];
        materials.bind(e);
        [e setFragmentTexture:light atIndex:0];[e setFragmentTexture:atlas atIndex:1];
        [e setFragmentTexture:atlas atIndex:9];[e setFragmentTexture:atlas atIndex:10];
        frame.eye=vec(center,frame.eye.w);frame.sun.w=0;
        V directions[]={{0,0,-1},{1,0,0},{0,0,1},{-1,0,0}};
        M projection=perspective(1,90,320);
        projection.columns[0].x=projection.columns[1].y=1;
        for(int i=0;i<4;i++){
            MTLViewport rect={double((i%2)*faceSize),double((i/2)*faceSize),faceSize,faceSize,0.,1.};
            [e setViewport:rect];
            frame.vp=mul(projection,look(center,center+directions[i]));
            [e setFragmentBytes:&frame length:sizeof frame atIndex:1];
            [e setVertexBytes:&frame length:sizeof frame atIndex:1];
            models(e,1,false,true);
        }
        [e endEncoding];
        probeMap=map;probeCenter=center;
    }
    void draw(Game& g,Texture target,id<CAMetalDrawable> drawable=nil){
        if(w!=int(target.width)||h!=int(target.height)){
            w=target.width;h=target.height;scene=tex(w,h,HDR);depth=tex(w,h,Depth,samples);
            resolvedDepth=samples>1?tex(w,h,Depth):depth;
            ms=samples>1?tex(w,h,HDR,samples):nil;glow=tex(max(1,w/5),max(1,h/5),HDR);
        }
        int idMap=g.mode==Garage?-1:g.finale()?9:g.map;
        if(map!=idMap||heist!=g.chase()){map=idMap;heist=g.chase();Mesh env;env.scenery(g,map);upload(World,env);}
        view.compose(g);ui.draw(g,w,h);
        auto vp=mul(perspective(float(w)/h,view.lens,g.flyover()||map==9?1750.f:720.f),look(view.eye,view.aim));
        bool night=map==2||(map>=5&&map<=8)||map==10;
        V sun=night?norm(V{.29f,.22f,1.f}):norm(V{.32f,map<0?.14f:map==0||map==9?.185f:.52f,-1.f});
        V focus=view.aim;
        float r=map<0?9.f:map==9&&view.eye.y>20?145.f:map>=5&&map!=7?23.f:50.f;
        // Stabilize the light projection on whole shadow texels.
        V right=norm(cross3(up,sun)),vertical=cross3(sun,right);
        float texel=2*r/light.width;
        for(V axis:{right,vertical})focus-=axis*remainderf(dot3(focus,axis),texel);
        M ortho=simd_matrix(V4{1/r,0,0,0},V4{0,1/r,0,0},V4{0,0,-1.f/360,0},V4{0,0,0,1});
        Frame f={vp,mul(ortho,look(focus+sun*180,focus)),simd_inverse(vp),vec(view.eye,g.t),vec(sun,1),
            V4{float(w),float(map),g.mode==Race?smooth(g.boost*3):0.f,float(h)},V4{0,0,0,0},V4{},V4{}};
        if(map==2){
            auto a=g.road.at(g.s);
            V car=a.p+a.right*g.x,forward=norm(a.dir*cosf(g.yaw)+a.right*sinf(g.yaw));
            f.headlamps={car.x,car.z,forward.x,forward.z};
        }
        if(g.sailing()&&g.mode!=Garage){
            auto a=g.road.at(g.s);V p=a.p+a.right*g.x;
            f.wake={p.x,p.z,g.road.reverse?-1.f:1.f,min(1.f,g.v/28)*smooth(1-p.y)};
        }
        auto cb=[queue commandBuffer];
        Encoder e=[cb renderCommandEncoderWithDescriptor:pass(nil,light)];
        [e setDepthStencilState:write];[e setRenderPipelineState:shadow];[e setDepthBias:.000016 slopeScale:1.1 clamp:0];
        [e setVertexBytes:&f length:sizeof f atIndex:1];models(e,0);[e endEncoding];
        bool reflective=map<0||(map<=3&&!g.walking()&&!g.inside());
        f.sun.w=reflective?1:0;
        if(reflective){
            V center={1.43,2.18,0};
            if(map>=0){
                auto a=g.road.at(g.s);
                center=a.p+a.right*g.x+up*1.17f;
            }
            float travel=simd_length(center-probeCenter);
            if(probeMap!=map||travel>=2.5f){
                blendProbe=probeMap==map&&travel<5.f;
                Texture recycle=previous;previous=surroundings;surroundings=recycle;
                captureSurroundings(cb,f,center);
                travel=0;
            }
            f.shutter.w=blendProbe?smooth(travel/2.5f):1.f;
        }else probeMap=-99;
        if(map>=0&&map<=3&&g.mode==Race&&!g.walking()&&!g.flyover()&&g.v>12){
            V step=g.road.at(g.s).dir*(min(g.v,80.f)/90.f);
            f.shutter.x=step.x;f.shutter.y=step.y;f.shutter.z=step.z;
        }
        if(g.inside()){
            Frame rear=f;
            rear.vp=mul(perspective(512.f/144,36),look(view.mirrorEye,view.mirrorAim));
            rear.inv=simd_inverse(rear.vp);rear.eye=vec(view.mirrorEye,g.t);
            e=[cb renderCommandEncoderWithDescriptor:pass(mirror,mirrorDepth)];
            [e setFragmentBytes:&rear length:sizeof rear atIndex:1];[e setVertexBytes:&rear length:sizeof rear atIndex:1];
            materials.bind(e);[e setFragmentTexture:atlas atIndex:9];[e setFragmentTexture:atlas atIndex:10];
            [e setDepthStencilState:write];[e setRenderPipelineState:rearSolid];
            [e setFragmentTexture:light atIndex:0];[e setFragmentTexture:atlas atIndex:1];
            models(e,1,true);[e setDepthStencilState:read];
            [e setRenderPipelineState:rearSky];[e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
            [e setRenderPipelineState:rearSolid];models(e,2,true);[e endEncoding];
        }
        auto mainPass=pass(ms?ms:scene,depth,ms?scene:nil);
        auto z=mainPass.depthAttachment;
        z.storeAction=ms?MTLStoreActionMultisampleResolve:MTLStoreActionStore;
        if(ms){z.resolveTexture=resolvedDepth;z.depthResolveFilter=MTLMultisampleDepthResolveFilterMin;}
        e=[cb renderCommandEncoderWithDescriptor:mainPass];
        [e setFragmentTexture:mirror atIndex:1];[e setFragmentTexture:surroundings atIndex:9];
        [e setFragmentTexture:blendProbe?previous:surroundings atIndex:10];
        [e setFragmentBytes:&f length:sizeof f atIndex:1];[e setVertexBytes:&f length:sizeof f atIndex:1];
        materials.bind(e);
        [e setDepthStencilState:write];[e setRenderPipelineState:solid];[e setFragmentTexture:light atIndex:0];
        models(e,1);[e setDepthStencilState:read];
        [e setRenderPipelineState:sky];[e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        [e setRenderPipelineState:solid];models(e,2);[e endEncoding];
        e=[cb renderCommandEncoderWithDescriptor:pass(glow)];
        [e setRenderPipelineState:extract];[e setFragmentTexture:scene atIndex:0];
        [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];[e endEncoding];
        e=[cb renderCommandEncoderWithDescriptor:pass(target)];
        [e setRenderPipelineState:bloom];[e setFragmentTexture:scene atIndex:0];[e setFragmentTexture:glow atIndex:1];[e setFragmentTexture:resolvedDepth atIndex:2];
        [e setFragmentBytes:&f length:sizeof f atIndex:1];
        [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        if(!ui.verts.empty()){
            auto b=[device newBufferWithBytes:ui.verts.data() length:ui.verts.size()*sizeof(Glyph) options:MTLResourceStorageModeShared];
            [e setRenderPipelineState:overlay];[e setFragmentTexture:atlas atIndex:0];[e setVertexBuffer:b offset:0 atIndex:0];
            [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:ui.verts.size()];
        }
        [e endEncoding];
        if(drawable)[cb presentDrawable:drawable];
        [cb commit];
        if(!drawable){
            [cb waitUntilCompleted];
            if(cb.error)throw runtime_error(cb.error.localizedDescription.UTF8String);
        }
    }
    void capture(Game& g,string name,int width=1440,int height=810){
        Texture target=tex(width,height,Display,1,true);draw(g,target);
        auto image=[[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nil pixelsWide:w pixelsHigh:h bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:w*4 bitsPerPixel:32];
        auto bytes=image.bitmapData;
        [target getBytes:bytes bytesPerRow:w*4 fromRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0];
        for(int i=0;i<w*h;i++)swap(bytes[i*4],bytes[i*4+2]);
        auto png=[image representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
        if(![png writeToFile:[NSString stringWithFormat:@"build/%s.png",name.c_str()] atomically:YES])throw runtime_error("capture");
    }
};
