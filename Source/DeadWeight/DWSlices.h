#pragma once

namespace DW
{
struct Band { float Length; bool Stretch; };

// Protect the ornament sizes, distributing leftover space to plain sections.
// No negative rectangles even when a frame is smaller than its end caps.
template<int N>
void Slice(const Band (&Bands)[N], float Size, float Scale, float (&Edges)[N+1])
{
    float Fixed=0, Elastic=0;
    for(const Band& B:Bands) (B.Stretch?Elastic:Fixed)+=B.Length;
    if(Fixed*Scale>Size) Scale=Size/Fixed;
    const float Rest=Size-Fixed*Scale;
    const float Factor=Elastic>0 && Rest>0 ? Rest/Elastic : 0;
    Edges[0]=0;
    for(int I=0;I<N-1;++I) {
        const float Next=Edges[I]+Bands[I].Length*(Bands[I].Stretch?Factor:Scale);
        Edges[I+1]=Next<Size?Next:Size;
    }
    Edges[N]=Size;
}
}
