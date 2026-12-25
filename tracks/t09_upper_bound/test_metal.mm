#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include <cstdio>
int main() {
    @autoreleasepool {
        id<MTLDevice> dev = MTLCreateSystemDefaultDevice();
        printf("Metal Device: %s (maxThreadsPerTG=%lu, maxTGMEM=%lu)\n",
               [[dev name] UTF8String], (unsigned long)[dev maxThreadsPerThreadgroup].width,
               (unsigned long)[dev maxThreadgroupMemoryLength]);
        NSString *src = @"#include <metal_stdlib>\nusing namespace metal;\nkernel void add1(device uint *a [[buffer(0)]], uint id [[thread_position_in_grid]]) { a[id] = simd_shuffle_xor(a[id], 1) + 1; }\n";
        NSError *err = nil;
        id<MTLLibrary> lib = [dev newLibraryWithSource:src options:nil error:&err];
        if (!lib) { printf("ERR: %s\n", [[err localizedDescription] UTF8String]); return 1; }
        id<MTLFunction> fn = [lib newFunctionWithName:@"add1"];
        id<MTLComputePipelineState> pso = [dev newComputePipelineStateWithFunction:fn error:&err];
        id<MTLBuffer> buf = [dev newBufferWithLength:128 options:MTLResourceStorageModeShared];
        uint32_t *p = (uint32_t*)[buf contents];
        for (int i=0;i<32;i++) p[i] = i*10;
        id<MTLCommandQueue> q = [dev newCommandQueue];
        id<MTLCommandBuffer> cb = [q commandBuffer];
        id<MTLComputeCommandEncoder> enc = [cb computeCommandEncoder];
        [enc setComputePipelineState:pso];
        [enc setBuffer:buf offset:0 atIndex:0];
        [enc dispatchThreads:MTLSizeMake(32,1,1) threadsPerThreadgroup:MTLSizeMake(32,1,1)];
        [enc endEncoding]; [cb commit]; [cb waitUntilCompleted];
        printf("Metal simd_shuffle_xor test: p[0]=%u (expect 11), p[1]=%u (expect 1)\n", p[0], p[1]);
    }
    return 0;
}
