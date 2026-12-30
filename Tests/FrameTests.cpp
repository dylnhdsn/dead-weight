// Standalone C++20. Only Source/DeadWeight is needed on the include path.
#include "DWSlices.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <limits>

namespace
{
using DW::Band;

void Near(const char* What, int Index, float Got, float Expected, float Size, float Scale)
{
    const float Tolerance = 8.f * std::numeric_limits<float>::epsilon() * Size;
    if (std::isfinite(Got) && std::abs(Got - Expected) <= Tolerance) return;
    std::fprintf(stderr, "%s[%d] at size %.9g, scale %.9g: expected %.9g, got %.9g\n",
        What, Index, Size, Scale, Expected, Got);
    std::exit(1);
}

template<int N>
void CheckEdges(const Band (&Bands)[N], float Size, float Scale, const float (&Expected)[N+1])
{
    float Edges[N+1];
    for (float& Edge : Edges) Edge = std::numeric_limits<float>::quiet_NaN();
    DW::Slice(Bands, Size, Scale, Edges);
    for (int I = 0; I <= N; ++I)
        Near("edge", I, Edges[I], Expected[I], Size, Scale);
}

// Check band lengths separately from the hand-calculated boundary examples.
// All bands of one type must consume the same number of pixels per source unit.
template<int N>
void CheckSizes(const Band (&Bands)[N])
{
    float Fixed = 0;
    for (const Band& B : Bands) if (!B.Stretch) Fixed += B.Length;
    for (float Scale : {.375f, 2.f / 3.f, .75f, 1.f, 1.125f, 1.4f, 2.f})
    for (float Size : {.5f, 17.f, 36.f, 52.f, 76.f, 127.25f, 416.f, 810.f, 1440.f, 3440.f})
    {
        float Edges[N+1] = {};
        DW::Slice(Bands, Size, Scale, Edges);
        Near("start", 0, Edges[0], 0.f, Size, Scale);
        Near("end", N, Edges[N], Size, Size, Scale);
        float StretchRatio = -1.f;
        for (int I = 0; I < N; ++I)
        {
            const float Width = Edges[I+1] - Edges[I];
            if (Width < 0.f) Near("reversed band", I, Width, 0.f, Size, Scale);
            if (!Bands[I].Stretch)
            {
                const float Ratio = Size < Fixed * Scale ? Size / Fixed : Scale;
                Near("fixed width", I, Width, Bands[I].Length * Ratio, Size, Scale);
            }
            else if (Size <= Fixed * Scale)
                Near("collapsed stretch", I, Width, 0.f, Size, Scale);
            else if (StretchRatio < 0.f)
                StretchRatio = Width / Bands[I].Length;
            else
                Near("proportional stretch", I, Width, StretchRatio * Bands[I].Length, Size, Scale);
        }
    }
}
}

int main()
{
    constexpr Band Vertical[] = {{17,false}, {90,true}, {23,false}};
    CheckEdges(Vertical, 256, 1, {0,17,233,256});
    CheckEdges(Vertical, 120.5f, .75f, {0,12.75f,103.25f,120.5f});
    CheckEdges(Vertical, 80, 2, {0,34,34,80});
    CheckEdges(Vertical, 25, 1.25f, {0,10.625f,10.625f,25});
    CheckSizes(Vertical);

    // Two differently sized spans surround a rigid, off-centre ornament.
    constexpr Band Horizontal[] = {{12,false}, {20,true}, {32,false}, {60,true}, {16,false}};
    CheckEdges(Horizontal, 460, 1, {0,12,112,144,444,460});
    CheckEdges(Horizontal, 155.5f, 1.125f, {0,13.5f,35.5f,71.5f,137.5f,155.5f});
    CheckEdges(Horizontal, 48, .8f, {0,9.6f,9.6f,35.2f,35.2f,48});
    CheckEdges(Horizontal, 15, 1.75f, {0,3,3,11,11,15});
    CheckSizes(Horizontal);

    constexpr Band EndSpans[] = {{3,true}, {18,false}, {2,true}};
    CheckEdges(EndSpans, 109, .5f, {0,60,69,109});
    CheckEdges(EndSpans, 8, 2, {0,0,8,8});
    CheckSizes(EndSpans);

    constexpr Band AllStretch[] = {{1,true}, {2,true}, {5,true}};
    CheckEdges(AllStretch, 120, 1.75f, {0,15,45,120});
    CheckSizes(AllStretch);
    std::puts("PASS  291 frame layouts covering fixed caps, proportional stretches and collapse");
}
