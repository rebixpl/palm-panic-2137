#pragma once
#include <cmath>

// clang-cl vector types keep the same swizzles and column layout as Metal.
using simd_float2=float __attribute__((ext_vector_type(2)));
using simd_float3=float __attribute__((ext_vector_type(3)));
using simd_float4=float __attribute__((ext_vector_type(4)));
struct simd_float4x4 {simd_float4 columns[4];};
inline constexpr simd_float4x4 matrix_identity_float4x4={{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}}};
inline float simd_dot(simd_float2 a,simd_float2 b){return a.x*b.x+a.y*b.y;}
inline float simd_dot(simd_float3 a,simd_float3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline simd_float3 simd_cross(simd_float3 a,simd_float3 b){return a.yzx*b.zxy-a.zxy*b.yzx;}
template<typename T> inline float simd_length_squared(T v){return simd_dot(v,v);}
template<typename T> inline float simd_length(T v){return std::sqrt(simd_length_squared(v));}
template<typename T> inline T simd_normalize(T v){return v/simd_length(v);}
inline float simd_distance(simd_float3 a,simd_float3 b){return simd_length(a-b);}
inline simd_float4x4 simd_matrix(simd_float4 x,simd_float4 y,simd_float4 z,simd_float4 p){return {{x,y,z,p}};}
inline simd_float4 simd_mul(const simd_float4x4& m,simd_float4 v){
    auto& c=m.columns;return c[0]*v.x+c[1]*v.y+c[2]*v.z+c[3]*v.w;
}
inline simd_float4x4 simd_mul(const simd_float4x4& a,const simd_float4x4& b){
    simd_float4x4 r;
    for(int i=0;i<4;i++)r.columns[i]=simd_mul(a,b.columns[i]);
    return r;
}
inline simd_float4x4 rotation(float angle,simd_float3 axis){
    const float c=std::cos(angle),s=std::sin(angle);
    auto m=matrix_identity_float4x4;
    for(int j=0;j<3;j++){
        simd_float3 v=m.columns[j].xyz;
        m.columns[j].xyz=c*v+s*simd_cross(axis,v)+(1-c)*axis*axis[j];
    }
    return m;
}
