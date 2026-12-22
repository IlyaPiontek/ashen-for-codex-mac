#pragma once
#include <algorithm>
#import <Metal/Metal.h>
#import <MetalKit/MetalKit.h>
#import <QuartzCore/QuartzCore.h>
#include "mac_window.h"
#include "objects.h"
namespace ashen {
struct ViewData {V4 eye,r,u,f,info,fx,plane;};
struct MetalLive {
 id<MTLDevice> dev=MTLCreateSystemDefaultDevice();
 id<MTLCommandQueue> queue;
 CAMetalLayer *layer;
 id<MTLRenderPipelineState> solid,clear,shadow,finish,scaleUp;
 id<MTLDepthStencilState> write,read;
 id<MTLBuffer> verts;
 id<MTLTexture> tex[4],hdr,depth,sun,reflected,refDepth,film;
 vector<Pose> previous;vector<int> active;
 Scene stream; // CPU deformed geometry, immutable for each submitted frame
 bool hadStream=false;
 int w=0,h=0;
 id<MTLTexture> target(int x,int y,MTLPixelFormat fmt){
 auto desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:fmt width:x height:y mipmapped:NO];
 desc.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;desc.storageMode=MTLStorageModePrivate;
 return [dev newTextureWithDescriptor:desc];}
 void start(Assembly& a,NSString* shader,NSArray* images){
 if(!dev)throw runtime_error("Metal device unavailable");
 queue=[dev newCommandQueue];layer=[CAMetalLayer layer];layer.device=dev;
 layer.pixelFormat=MTLPixelFormatBGRA8Unorm;layer.framebufferOnly=YES;
 NSError* err=nil;
 auto lib=[dev newLibraryWithSource:shader options:nil error:&err];
 if(!lib)throw runtime_error(err.localizedDescription.UTF8String);
 auto make=[&](NSString *vs,NSString *fs,bool blend,bool post)->id<MTLRenderPipelineState>{
 auto d=[MTLRenderPipelineDescriptor new];d.vertexFunction=[lib newFunctionWithName:vs];
 if(fs){
 d.fragmentFunction=[lib newFunctionWithName:fs];
 auto c=d.colorAttachments[0];c.pixelFormat=post?layer.pixelFormat:MTLPixelFormatRGBA16Float;
 if(blend){c.blendingEnabled=YES;c.sourceRGBBlendFactor=MTLBlendFactorSourceAlpha;c.destinationRGBBlendFactor=MTLBlendFactorOneMinusSourceAlpha;}}
 if(!post)d.depthAttachmentPixelFormat=MTLPixelFormatDepth32Float;
 NSError* e=nil;auto p=[dev newRenderPipelineStateWithDescriptor:d error:&e];if(!p)throw runtime_error(e.localizedDescription.UTF8String);return p;};
 shadow=make(@"caster",nil,false,false);solid=make(@"project",@"shade",false,false);clear=make(@"project",@"shade",true,false);finish=make(@"screen",@"develop",false,true);
 scaleUp=make(@"screen",@"enlarge",false,true);
 auto ds=[MTLDepthStencilDescriptor new];ds.depthCompareFunction=MTLCompareFunctionLess;ds.depthWriteEnabled=YES;write=[dev newDepthStencilStateWithDescriptor:ds];ds.depthWriteEnabled=NO;read=[dev newDepthStencilStateWithDescriptor:ds];
 auto load=[[MTKTextureLoader alloc]initWithDevice:dev];
 for(int i=0;i<4;i++){tex[i]=[load newTextureWithContentsOfURL:[NSURL fileURLWithPath:images[i]] options:@{MTKTextureLoaderOptionSRGB:@YES,MTKTextureLoaderOptionGenerateMipmaps:@YES} error:&err];if(!tex[i])throw runtime_error(err.localizedDescription.UTF8String);}
 verts=[dev newBufferWithBytes:a.mesh.v.data() length:a.mesh.v.size()*sizeof(Vertex) options:MTLResourceStorageModeShared];
 sun=target(2048,2048,MTLPixelFormatDepth32Float);
 }
 id<MTLCommandBuffer> render(Assembly& a,ViewData cam,id<MTLTexture> out,id<CAMetalDrawable> drawable,float scale){
 int x=int(out.width*scale),y=int(out.height*scale);
 if(x!=w||y!=h){w=x;h=y;hdr=target(x,y,MTLPixelFormatRGBA16Float);film=target(x,y,MTLPixelFormatBGRA8Unorm);depth=target(x,y,MTLPixelFormatDepth32Float);reflected=target(x/2,y/2,MTLPixelFormatRGBA16Float);refDepth=target(x/2,y/2,MTLPixelFormatDepth32Float);}
 auto cmd=[queue commandBuffer];
 // Refresh shadows only after rigid parts move or change visibility.
 bool dirty=previous.size()!=a.parts.size()||hadStream||!stream.v.empty();
 hadStream=!stream.v.empty();
 id<MTLBuffer> animated=nil;
 if(hadStream)animated=[dev newBufferWithBytes:stream.v.data() length:stream.v.size()*sizeof(Vertex) options:MTLResourceStorageModeShared];
 previous.resize(a.parts.size());active.resize(a.parts.size());
 for(size_t i=0;i<a.parts.size();i++){
 auto& p=a.parts[i];
 if(!p.casts||p.glass)continue;
 auto& was=previous[i];auto& t=p.transform;
 dirty|=active[i]!=p.visible||simd_any(t.x!=was.x)||simd_any(t.y!=was.y)||simd_any(t.o!=was.o);
 was=t;active[i]=p.visible;}
 for(int pass=dirty?0:1;pass<3;pass++){
 bool mirror=pass==1;
 cam.info.z=mirror?(cam.info.z==2?2:1):pass==2?(cam.info.z==2?-2:0):cam.info.z;
 auto desc=[MTLRenderPassDescriptor renderPassDescriptor];
 auto z=desc.depthAttachment;z.texture=mirror?refDepth:pass?depth:sun;z.loadAction=MTLLoadActionClear;z.storeAction=MTLStoreActionStore;z.clearDepth=1;
 if(pass){auto c=desc.colorAttachments[0];c.texture=mirror?reflected:hdr;c.loadAction=MTLLoadActionClear;c.storeAction=MTLStoreActionStore;c.clearColor=MTLClearColorMake(.022,.025,.042,1);}
 auto enc=[cmd renderCommandEncoderWithDescriptor:desc];
 [enc setRenderPipelineState:pass?solid:shadow];[enc setDepthStencilState:write];
 [enc setVertexBuffer:verts offset:0 atIndex:0];[enc setVertexBytes:&cam length:sizeof(cam) atIndex:1];
 if(pass){[enc setFragmentBytes:&cam length:sizeof(cam) atIndex:1];for(int i=0;i<4;i++)[enc setFragmentTexture:tex[i] atIndex:i];[enc setFragmentTexture:sun atIndex:4];[enc setFragmentTexture:mirror?tex[0]:reflected atIndex:5];}
 for(int transparent=0;transparent<=(pass==2?1:0);transparent++){
 if(transparent){[enc setDepthStencilState:read];[enc setRenderPipelineState:clear];}
 for(auto& p:a.parts)if(p.visible&&p.glass==transparent&&(pass||p.casts)){
 [enc setVertexBytes:&p.transform length:sizeof(Pose) atIndex:2];[enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:p.first vertexCount:p.count];}
 if(!transparent&&animated){
 Pose identity;
 [enc setVertexBuffer:animated offset:0 atIndex:0];[enc setVertexBytes:&identity length:sizeof(Pose) atIndex:2];
 [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:stream.v.size()];
 [enc setVertexBuffer:verts offset:0 atIndex:0];}
 }
 [enc endEncoding];}
 auto d=[MTLRenderPassDescriptor renderPassDescriptor];d.colorAttachments[0].texture=scale<1?film:out;d.colorAttachments[0].storeAction=MTLStoreActionStore;
 if(scale<.9)cam.info.z=-4;
 auto e=[cmd renderCommandEncoderWithDescriptor:d];[e setRenderPipelineState:finish];[e setFragmentTexture:hdr atIndex:0];[e setFragmentTexture:depth atIndex:1];[e setFragmentBytes:&cam length:sizeof(cam) atIndex:1];[e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];[e endEncoding];
 if(scale<1){
 d.colorAttachments[0].texture=out;
 auto blit=[cmd renderCommandEncoderWithDescriptor:d];[blit setRenderPipelineState:scaleUp];[blit setFragmentTexture:film atIndex:0];[blit drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];[blit endEncoding];}
 if(drawable)[cmd presentDrawable:drawable];[cmd commit];return cmd;}
};
}
