#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

/** Little-endian DZB1 bind mesh and four 24 Hz skinning palettes. */
namespace DzBestiary {
struct Vertex {
    float Position[3],Normal[3];
    uint8_t Color[4],Joint[4];
    float Weight[4];
};
struct Matrix {float M[12];};
static_assert(sizeof(Vertex)==48 && sizeof(Matrix)==48);
struct Clip {
    uint32_t Frames=0;
    float Duration=0;
    std::vector<Matrix> Keys;
};
struct Reader {
    const uint8_t* Data;
    size_t Remaining;
    /** Never advance past the file, including for a short final frame. */
    bool Read(void* Out,size_t Bytes){
        if(Bytes>Remaining) return false;
        std::memcpy(Out,Data,Bytes);Data+=Bytes;Remaining-=Bytes;return true;
    }
};
struct Mesh {
    uint32_t Bones=0;
    std::vector<Vertex> Vertices;
    std::vector<int32_t> Indices;
    Clip Clips[4];
    /** Reject invalid references and nonfinite weights before touching the renderer. */
    bool Valid() const {
        for(auto I:Indices) if(I<0 || size_t(I)>=Vertices.size()) return false;
        for(const auto& V:Vertices){
            float Total=0;
            for(int K=0;K<4;++K){
                if(V.Joint[K]>=Bones || !(V.Weight[K]>=0 && V.Weight[K]<=1)) return false;
                Total+=V.Weight[K];
            }
            if(std::abs(Total-1.f)>.001f) return false;
            for(int K=0;K<3;++K)
                if(!(std::abs(V.Position[K])<1000 && std::abs(V.Normal[K])<2)) return false;
        }
        for(const auto& C:Clips)
            for(const auto& Key:C.Keys) for(float X:Key.M) if(!(std::abs(X)<2000)) return false;
        return true;
    }
    /** Decode bounded counts from a shipped asset. */
    bool Load(const uint8_t* Data,size_t Bytes){
        Reader R{Data,Bytes};
        uint32_t H[4];
        if(!R.Read(H,sizeof(H)) || std::memcmp(H,"DZB1",4)!=0 ||
           !H[1] || H[1]>120000 || !H[2] || H[2]>500000 || H[2]%3 || !H[3] || H[3]>128) return false;
        Bones=H[3];Vertices.resize(H[1]);Indices.resize(H[2]);
        if(!R.Read(Vertices.data(),Vertices.size()*sizeof(Vertex)) ||
           !R.Read(Indices.data(),Indices.size()*sizeof(int32_t))) return false;
        for(auto& C:Clips){
            if(!R.Read(&C.Frames,4) || !R.Read(&C.Duration,4) || C.Frames<2 ||
               C.Frames>240 || !(C.Duration>.01f && C.Duration<=10.f)) return false;
            C.Keys.resize(C.Frames*Bones);
            if(!R.Read(C.Keys.data(),C.Keys.size()*sizeof(Matrix))) return false;
        }
        return !R.Remaining && Valid();
    }
    /** Interpolate adjacent skin matrices in a normalized clip, including its endpoint. */
    void Sample(int Index,float Phase,Matrix* Palette) const {
        const Clip& C=Clips[Index];
        const float Frame=std::clamp(Phase,0.f,1.f)*(C.Frames-1);
        const uint32_t I=std::min(uint32_t(Frame),C.Frames-2);
        for(uint32_t J=0;J<Bones;++J){
            const auto& A=C.Keys[I*Bones+J];const auto& B=C.Keys[(I+1)*Bones+J];
            for(int K=0;K<12;++K) Palette[J].M[K]=A.M[K]+(B.M[K]-A.M[K])*(Frame-I);
        }
    }
};
/** Blend four affine influences. Normals do not receive translation. */
inline void Skin(const Vertex& V,const Matrix* Palette,float* P,float* N){
    for(int K=0;K<4;++K){
        const float W=V.Weight[K];
        if(W<=0) continue;
        const float* M=Palette[V.Joint[K]].M;
        for(int J=0;J<3;++J,M+=4){
            P[J]+=W*(M[0]*V.Position[0]+M[1]*V.Position[1]+M[2]*V.Position[2]+M[3]);
            N[J]+=W*(M[0]*V.Normal[0]+M[1]*V.Normal[1]+M[2]*V.Normal[2]);
        }
    }
}
}
