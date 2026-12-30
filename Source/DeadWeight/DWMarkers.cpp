#include "DWInkTextures.h"
#include "DWGame.h"
#include "ProceduralMeshComponent.h"

namespace DWDraw
{
struct Batch
{
    TArray<FVector> V;
    TArray<FColor> C;
    TArray<int32> T;
    void Flush(UProceduralMeshComponent* Component)
    {
        if(V.IsEmpty()) Component->ClearAllMeshSections();
        else Component->CreateMeshSection(0,V,T,{},{},C,{},false);
    }
    void Soft(float X,float Y,float Z,float W,float D,uint8 Alpha)
    {
        const int32 Base=V.Num();
        V.Add(FVector(X,Y,Z)); C.Add(FColor(0,0,0,Alpha));
        for(int I=0;I<32;++I) {
            float A=I*UE_PI/16;
            V.Add(FVector(X+W*FMath::Cos(A),Y+D*FMath::Sin(A),Z));
            C.Add(FColor(0,0,0,0));
            T.Append({Base,Base+1+I,Base+1+(I+1)%32});
        }
    }
    void Quad(FVector A,FVector B,FVector D,FVector E,FColor Paint,float Shade=1)
    {
        int32 I=V.Num(); V.Append({A,B,D,E});
        FColor Color=(FLinearColor::FromSRGBColor(Paint)*Shade).ToFColor(false);
        for(int J=0;J<4;++J) C.Add(Color);
        T.Append({I,I+1,I+2,I,I+2,I+3});
    }
    void Block(float X,float Y,float Z,float W,float D,float H,FColor Paint)
    {
        float L=X-W/2,R=X+W/2,U=Z+H;
        Quad({L,Y,Z},{R,Y,Z},{R,Y,U},{L,Y,U},Paint);
        Quad({L,Y,U},{R,Y,U},{R,Y+D,U},{L,Y+D,U},Paint,1.48f);
    }
    void Diamond(float X,float Y,float Z,float Radius,FColor Paint)
    {
        Quad({X-Radius,Y,Z},{X,Y,Z+Radius},{X+Radius,Y,Z},{X,Y,Z-Radius},Paint);
    }
};
}

void ADWPlayer::WhiteProps()
{
    DWDraw::Batch Shade,Paint;
    const auto& H=View.F[Seat];
    const float Floor=ArtMode&&!InCamp?6.f:.48f;
    auto Shadow=[&](float X,float Y,float Size,float Height) {
        float Fade=1.f-FMath::Clamp(Height/240,0.f,.8f);
        Shade.Soft(X,Y,Floor,83*Size,51*Size,95*Fade);
        Shade.Soft(X,Y,Floor+.04f,54*Size,28*Size,145*Fade*Fade);
    };
    if(InCamp) Shadow(CamX+60,0,1,0);
    else for(auto& U:View.F) {
        if(FMath::Abs(U.X-CamX)>Width*.64f || U.Status==DW::Escaped || (U.Status==DW::Dead && U.Age>=59)) continue;
        bool Distant=U.Lane!=H.Lane && U.Act!=DW::Shift;
        if(Distant && (FMath::Abs(U.X-H.X)<172 || (H.Focus>=0 && FMath::Abs(U.X-View.F[H.Focus].X)<165))) continue;
        float Lane=U.Act==DW::Shift?FMath::Lerp(float(U.From),float(U.Dest),FMath::SmoothStep(0.f,18.f,float(U.Age))):float(U.Lane);
        Shadow(U.X,(Lane-1)*430,Distant?.66f:1.f,U.Z);
    }
    if(!InCamp) {
        const FColor Gold(255,198,74),Ink(46,50,57),Stone(138,143,148),Mint(73,238,193);
        for(int I=0;I<6;++I) {
            float X=DW::WallX[I],Y=(DW::WallLane[I]-1)*430.f;
            if(FMath::Abs(X-CamX)>Width*.7f) continue;
            bool Active=H.Lane==DW::WallLane[I];
            float Height=Active?151.f:14.f;
            Paint.Block(X,Y-18,0,64,36,Height,Ink);
            Paint.Block(X,Y-19,1,48,36,Height-1,Stone);
            if(Active) {
                Paint.Block(X,Y-21,Height-7,74,42,10,Ink);
                Paint.Block(X,Y-21,Height-5,57,4,4,Gold);
                Paint.Block(X,Y-21,12,74,42,12,Ink);
                Paint.Diamond(X,Y-22,84,17,Ink);
                Paint.Block(X,Y-23,82,16,1,4,Gold);
            }
        }
        if(!ArtMode) for(auto& Crate:View.Chests) {
            if(!Crate.Items || FMath::Abs(Crate.X-CamX)>Width*.57f) continue;
            float X=Crate.X,Y=(Crate.Lane-1)*430+28;
            if(Crate.Lane!=H.Lane) {
                Paint.Diamond(X,Y,8,5,FColor(193,154,87)); continue;
            }
            Shadow(X,Y,.57f,0);
            Paint.Block(X,Y-15,1,46,30,28,Stone);
            Paint.Block(X,Y-16,18,48,32,4,Ink);
            Paint.Block(X,Y-17,1,12,34,29,Ink);
            Paint.Diamond(X,Y-18,19,5,Gold);
            Paint.Diamond(X,Y,49+3*FMath::Sin(4*Clock),6,Gold);
        }
        if(!ArtMode) for(int Side:{-1,1}) {
            float X=Side*DW::ExitX,Y=430*Side;
            if(FMath::Abs(X-CamX)>Width*.75f || H.Lane!=Side+1) continue;
            for(int Edge:{-1,1}) {
                Paint.Block(X+Edge*113,Y+56,0,14,22,205,Ink);
                Paint.Block(X+Edge*113,Y+55,8,5,1,189,Mint);
                Paint.Block(X+Edge*113,Y-51,1,5,108,1,Mint);
            }
            Paint.Block(X,Y+55,205,240,23,9,Ink);
            Paint.Block(X,Y-51,1,226,5,1,Mint);
            Paint.Block(X,Y+52,1,226,5,1,Mint);
        }
        if(!ArtMode && !DWSpellSheet()) for(auto& S:View.Shots) if(S.Life && S.Lane==H.Lane) {
            float Y=(S.Lane-1)*430-12;
            if(S.DX) {
                Paint.Block(S.X,Y,93,64,3,4,Ink);
                Paint.Diamond(S.X+(S.DX>0?30:-30),Y-1,95,8,Gold);
            } else if(S.Life<=9) {
                Paint.Block(S.X,Y,0,28,8,250,Mint);
                Paint.Block(S.X,Y-1,0,9,3,260,FColor::White);
            }
        }
    }
    Shade.Flush(Shadows); Paint.Flush(Markers);
}
