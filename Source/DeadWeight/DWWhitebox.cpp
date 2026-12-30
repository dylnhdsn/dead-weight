#include "DWWhitebox.h"
#include "DWSim.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace DWPractice
{
using V = FVector;
using C = FLinearColor;
constexpr int32 DeckReach=DW::Edge+1000;
constexpr int32 WallCount=int32(UE_ARRAY_COUNT(DW::WallX));
static_assert(UE_ARRAY_COUNT(DW::WallX)==UE_ARRAY_COUNT(DW::WallLane));

static C Paint(uint32 Hex)
{
    return C::FromSRGBColor(FColor((Hex>>16)&255,(Hex>>8)&255,Hex&255));
}

struct FHall
{
    TArray<V> Vertices;
    TArray<FColor> Values;
    TArray<int32> Indices;

    void Publish(UProceduralMeshComponent* Target,UMaterialInterface* Material)
    {
        Target->SetMaterial(0,Material);
        // Keep UVs constant. The entire hall uses a single quiet paint sample,
        // independent of any high-frequency etching on the skin material.
        Target->CreateMeshSection(0,Vertices,Indices,{}, {},Values,{},false);
    }

    void Point(V P,C Color)
    {
        Vertices.Add(P);
        Values.Add(Color.ToFColor(false));
    }

    void Quad(V A,V B,V D,V E,C CA,C CB,C CD,C CE)
    {
        const int32 I=Vertices.Num();
        Point(A,CA); Point(B,CB); Point(D,CD); Point(E,CE);
        Indices.Add(I); Indices.Add(I+1); Indices.Add(I+2);
        Indices.Add(I); Indices.Add(I+2); Indices.Add(I+3);
    }
    void Quad(V A,V B,V D,V E,C Color)
    {
        Quad(A,B,D,E,Color,Color,Color,Color);
    }
    void Face(double X0,double X1,double Y,double Z0,double Z1,C Low,C High)
    {
        Quad(V(X0,Y,Z0),V(X1,Y,Z0),V(X1,Y,Z1),V(X0,Y,Z1),Low,Low,High,High);
    }
    void Floor(double X0,double X1,double Y0,double Y1,double Z,C Front,C Back)
    {
        Quad(V(X0,Y0,Z),V(X1,Y0,Z),V(X1,Y1,Z),V(X0,Y1,Z),Front,Front,Back,Back);
    }
    void Block(double X,double Y,double Z,double Width,double Depth,double H,C Base)
    {
        const double A=X-Width*.5,B=X+Width*.5;
        Face(A,B,Y,Z,Z+H,Base*.86f,Base);
        Floor(A,B,Y,Y+Depth,Z+H,Base*1.32f,Base*1.2f);
        for(double U : {A,B})
        {
            Quad(V(U,Y,Z),V(U,Y+Depth,Z),V(U,Y+Depth,Z+H),V(U,Y,Z+H),Base*.74f);
        }
    }

    // World X runs right to left in the side camera. Keep this order in sync with the map.
    enum class District { Lock, Teeth, Deep, Causeway, Forge, Chapel, Cinder };
    static District DistrictAt(double X)
    {
        for(int32 I=0;I<WallCount;++I)
            if(X>=DW::WallX[I]) return District(I);
        return District::Cinder;
    }
    static C Inlay(District Area)
    {
        constexpr uint32 Pigments[]={0x45767d,0x696d75,0x4d736b,0x746f66,0x986246,0x716374,0x874f45};
        return Paint(Pigments[int32(Area)]);
    }

    // Project the faint shadow of the high windows across contiguous slabs.
    // Use cm endpoints on both sides of every joint to keep the gradient continuous.
    C Limestone(double X,double Y)
    {
        const double U=(X+Y*.22)/550.;
        const float Cosine=float(.5+.5*FMath::Cos(U*2.*UE_DOUBLE_PI));
        const float Key=Cosine*Cosine;
        const float AO=1.f-.24f*float(FMath::Clamp((Y-490.)/155.,0.,1.));
        constexpr uint32 Slab[]={0x9da9a9,0xa8aaad,0x9fa5a1,0xaaa8a3,0xa9a09a,0xaaa4a9,0xa59d99};
        return FMath::Lerp(Paint(Slab[int32(DistrictAt(X))]),Paint(0xd6cfc2),Key*.72f)*AO;
    }

    // Longitudinal inlays appear foreshortened from the eight-degree side camera.
    void FloorMark(double X,double Y)
    {
        const District Area=DistrictAt(X);
        const C Mark=Inlay(Area);
        auto Line=[&](double A,double B,double D,double E,double Thickness)
        {
            const V Start(X+A,Y+B,-.16), End(X+D,Y+E,-.16);
            const V Offset=V(B-E,D-A,0).GetSafeNormal()*Thickness*.5;
            Quad(Start-Offset,End-Offset,End+Offset,Start+Offset,Mark);
        };
        switch(Area)
        {
        case District::Lock:
            for(double T : {-32.,0.,32.}) Line(-17,T,17,T,9);
            break;
        case District::Teeth:
            for(double T : {-11.,11.}) { Line(T-10,-36,T,34,3); Line(T,34,T+10,-36,3); }
            break;
        case District::Deep:
            for(double T : {-12.,12.}) Line(T,-33,T,33,3);
            for(double T : {-19.,19.}) Line(-21,T,21,T,7);
            break;
        case District::Causeway:
            Line(-6,0,6,0,5.8); Line(0,-28,0,28,1.8);
            break;
        case District::Forge:
            for(double T : {-15.,0.,15.}) Line(T-6,-34,T+6,34,5);
            break;
        case District::Chapel:
            for(double S : {-1.,1.}) { Line(0,-47,S*15,0,3); Line(S*15,0,0,47,3); }
            Line(-3,0,3,0,13);
            break;
        case District::Cinder:
            Line(-14,-34,14,34,4); Line(-14,34,14,-34,4);
            break;
        }
    }

    // Flush hazard plates mark the exact blocked strip. Uprights are a separate prop.
    void WallFootprints()
    {
        const C Iron=Paint(0x414348), Ochre=Paint(0xbd8957), Rim=Paint(0xead8ac);
        for(int32 I=0;I<WallCount;++I)
        {
            const double X=DW::WallX[I],Y=(DW::WallLane[I]-1)*430.;
            const double Half=DW::WallBuffer;
            Floor(X-Half,X+Half,Y-199,Y+199,.02,Iron,Iron*.78f);
            for(double S : {-1.,1.})
            {
                const double Limit=X+S*Half;
                Floor(Limit-S*5,Limit,Y-199,Y+199,.07,Ochre,Rim);
                Floor(X-Half+5,X+Half-5,Y+S*176,Y+S*195,.08,Ochre,Ochre);
                for(int32 J=-2;J<=2;++J)
                {
                    const double B=Y+J*64.;
                    Quad(V(Limit-S*9,B-25,.10),V(Limit-S*26,B+5,.10),
                         V(Limit-S*26,B+27,.10),V(Limit-S*9,B-3,.10),Ochre);
                }
            }
        }
    }

    void Courses(double Y)
    {
        // Four 100 cm deep rows plus a 15 cm shoulder on each side.
        for(int32 I=-DeckReach/100;I<DeckReach/100;++I)
        {
            const double X=100.*I;
            for(int32 J=-2;J<2;++J)
            {
                const double Front=Y+100.*J, Back=Front+100.;
                auto Stone=[&](double U,double T){return Limestone(X+U,Front+T);};
                const double Z=-.44;
                Quad(V(X+.48,Front+.9,Z),V(X+99.52,Front+.9,Z),V(X+99.52,Back-.9,Z),V(X+.48,Back-.9,Z),
                    Stone(0,0),Stone(100,0),Stone(100,100),Stone(0,100));
                Floor(X+.48,X+99.52,Front-1.9,Front+1.9,Z+.06,Stone(0,0)*.62f,Stone(100,0)*.77f);
                Floor(X+.48,X+99.52,Front+1.9,Front+4,Z+.06,Stone(0,0)*1.17f,Stone(100,0)*1.04f);
            }
            if((I&1)==0) FloorMark(X,Y);
        }
        for(int32 Side : {-1,1})
        {
            const double Edge=Y+Side*200.;
            const C Bevel=Paint(0xc8c1b5), Joint=Paint(0x545250);
            Floor(-DeckReach,DeckReach,Edge,Edge+Side*15,-.39,Bevel,Joint);
            Floor(-DeckReach,DeckReach,Edge+Side*2,Edge+Side*6,-.24,Joint,Joint);
            if(Side==-1) continue;
            for(int32 I=-DeckReach/25;I<DeckReach/25;I++)
            {
                const double X=I*25.;
                const bool Major=I%4==0;
                const double W=Major ? 1.5 : .68;
                const C Ink=Major ? Paint(0x585652) : Paint(0x868077);
                Floor(X-W,X+W,Edge-(Major?29:13),Edge+2,-.12,Ink,Ink);
                if(I%16==0)
                {
                    Floor(X-17,X+17,Edge-11,Edge-2,-.08,Paint(0xa36f39),Paint(0xb58851));
                    Floor(X-1.6,X+1.6,Edge-24,Edge+2,-.04,Paint(0x574c40),Paint(0x574c40));
                }
            }
        }
    }

    void Deck()
    {
        const C Slate=Paint(0x777774), Seam=Paint(0x555655), Warm=Paint(0xd3a264);
        Floor(-DeckReach,DeckReach,-645,675,-1.5,Slate,Slate);
        for(int32 Lane=-1;Lane<=1;Lane++) Courses(430.*Lane);
        WallFootprints();

        // Long unbroken edges preserve the visual boundary through effects.
        for(int32 Side : {-1,1})
        {
            const double Y=215.*Side;
            Floor(-DeckReach,DeckReach,Y-8,Y+8,-.12,Seam,Seam*.76f);
            Floor(-DeckReach,DeckReach,Y-11,Y-8,-.1,Paint(0xf4ead3),Paint(0xf4ead3));
            for(int32 J=-DeckReach/400;J<=DeckReach/400;++J)
            {
                const double X=400.*J;
                Floor(X-19,X+19,Y-5,Y+5,-.08,Warm,Warm);
            }
        }

        // Behind the far lane a thin shadow line meets an unbroken sill.
        Floor(-DeckReach,DeckReach,645,730,-.65,Seam,Seam*.68f);
        Block(0,655,-5,2*DeckReach,49,11,Slate*.73f);
        Block(0,663,6,2*DeckReach,39,3,Paint(0xd5c4a4));
        Face(-DeckReach,DeckReach,724,-400,45,Seam*.77f,Paint(0x807e79));
        Block(0,692,43,2*DeckReach,44,5,Paint(0x918d84));
        for(int32 I=-DeckReach/200;I<=DeckReach/200;++I)
        {
            const double X=I*200.;
            Face(X-99.4,X+99.4,710,9,43,Paint(0x676563),Paint(0x8b8781));
            Face(X-99.4,X+99.4,709,41,43,Slate*.64f,Seam);
            if(I%2==0)
            {
                Face(X-11,X+11,707,38,40,Warm,Warm);
                Face(X-1,X+1,706,28,40,Warm,Warm);
            }
        }

        // Near apron continues below the closest lane, with a cutaway shadow
        // and recessed structural blocks instead of empty space under the floor.
        Face(-DeckReach,DeckReach,-633,-740,-1.45,Paint(0x2e3132),Paint(0x4f5253));
        Block(0,-649,-11,2*DeckReach,16,10.2,Paint(0x928e86));
        Block(0,-648,-16,2*DeckReach,17,2,Seam);
        for(int32 I=-DeckReach/200;I<=DeckReach/200;++I)
        {
            const double X=I*200.;
            Face(X-99.3,X+99.3,-639,-740,-167,Paint(0x303334),Paint(0x666868));
            Face(X-99.3,X+99.3,-639,-167,-57,Paint(0x666868),Paint(0x83837f));
            Face(X-99.3,X+99.3,-639,-57,-19,Paint(0x83837f),Paint(0x535454));
            Face(X-99.3,X-97.9,-640,-200,-19,Paint(0x686966),Paint(0x94918a));
            if(I%2==0)
            {
                Face(X-15,X+15,-640,-25,-22,Warm*.7f,Warm);
                Face(X-1.1,X+1.1,-641,-37,-22,Warm*.6f,Warm);
            }
        }
    }

    void Rib(V Origin,int32 Side,double HalfSpan,double Rise,double Thickness,int32 End,C Body)
    {
        // A paired quadratic gives the vault its pointed crown and vertical spring.
        auto At=[&](double U,double Offset)
        {
            return Origin+V(Side*(HalfSpan*U*U+Offset*(1.-U*U)),0,Rise*(1.37*U-.37*U*U)-U*Offset*.94);
        };
        const V Depth(0,78,0), Bias(0,-.6,0);
        for(int32 I=0;I<End;I++)
        {
            const double U=I/16., T=(I+1.)/16.;
            const V A=At(U,0), B=At(U,Thickness), D=At(T,Thickness), E=At(T,0);
            Quad(A,B,D,E,Body,Body*.9f,Body*.9f,Body);
            Quad(B,D,D+Depth,B+Depth,Body*.74f,Body*.75f,Body*1.02f,Body);
            Quad(A,E,E+Depth,A+Depth,Body*1.29f);
            Quad(A+Bias,At(U,3)+Bias,At(T,3)+Bias,E+Bias,Body*1.26f);
            Quad(At(U,Thickness-4)+Bias,B+Bias,D+Bias,At(T,Thickness-4)+Bias,Body*.73f);
            if(I==End-1 && End<16)
            {
                Quad(E,D,D+Depth,E+Depth,Body*1.48f);
                const V Corner=FMath::Lerp(E,D,.41);
                Quad(E,Corner,Corner+V(0,0,7),E+V(0,0,3),Body*.95f);
            }
        }
    }

    void Arcade()
    {
        const C Stone=Paint(0x98958e), Shadow=Paint(0x787977);
        for(int32 I=-3;I<=3;I++)
        {
            const double X=I*550.+30;
            // Background openings stay above the dark lower wall. Large
            // uninterrupted mid-values protect the fighter silhouettes.
            Face(X-276,X+276,1030,-340,-10,Shadow*.61f,Shadow*.87f);
            Face(X-276,X+276,1030,-10,67,Shadow*.87f,Paint(0x9b9a96));
            Block(X,1022,67,549,48,3,Paint(0x888782));
            for(int32 Side : {-1,1})
            {
                // A narrow contact shadow through a broad area of bounced light.
                const double L=X+Side*40., R=X+Side*137.;
                Quad(V(L,1019,-9),V(R,1019,-9),V(R,1019,67),V(L,1019,67),
                    Shadow*.59f,Shadow*.87f,Paint(0x9b9a96),Paint(0x84837f));
            }
            Block(X,876,-150,112,98,268,Stone*.95f);
            Block(X,838,-145,65,50,260,Stone);
            Block(X,824,-140,30,22,258,Stone*1.07f);
            Face(X-33,X-29,837,-86,116,Stone*.66f,Stone*.84f);
            Face(X+27,X+32.5,837,-86,116,Stone*.78f,Stone*.81f);
            Block(X,814,110,116,142,8,Stone*.92f);
            Block(X,811,120,127,145,9,Stone*1.07f);
            // An unlit bronze datum aligns all piers at the same height.
            Face(X-15,X+15,821,49,51,Paint(0xc9a36b),Paint(0xd3b884));
            for(int32 Side : {-1,1})
            {
                int32 End=16;
                if((I+9)%3==0 && Side==1) End=9;
                if((I+9)%3==1 && Side==-1) End=6;
                Rib(V(X,837,129),Side,275,220,52,End,Stone);
            }
        }
    }

    void Gallery()
    {
        const C Fog=Paint(0xaaa9a4), Sky=Paint(0xece8df);
        Face(-DeckReach,DeckReach,2050,-1100,1200,Paint(0xaaa8a2),Sky);
        Face(-DeckReach,DeckReach,1780,-920,70,Paint(0x999b99),Fog);
        Face(-DeckReach,DeckReach,1780,70,237,Fog,Paint(0xdedbd3));
        Face(-DeckReach,DeckReach,1780,237,320,Paint(0xdedbd3),Sky);
        Face(-DeckReach,DeckReach,1780,320,1150,Sky,Paint(0xdedbd3));
        for(int32 I=-3;I<=3;++I)
        {
            const double X=320.*I-100;
            const C Mist=Paint(0xaaa8a2);
            Block(X,1370,-550,50,66,656,Mist*.89f);
            Block(X,1362,91,63,83,6,Mist*.91f);
            Block(X,1361,102,66,84,6,Mist);
            for(int32 Side : {-1,1})
            {
                const bool Broken=((I+17)%4==2 && Side==1) || ((I+17)%4==3 && Side==-1);
                Rib(V(X,1370,108),Side,160,149,24,Broken?8:16,Mist);
            }
        }
    }
    #include "DWWest.inl"
    #include "DWWorks.inl"
    #include "DWEast.inl"
};
}

ADWWhitebox::ADWWhitebox()
{
    PrimaryActorTick.bCanEverTick=false;
    Deck=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Training floor"));
    SetRootComponent(Deck);
    Arcade=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Blind arcade"));
    Arcade->SetupAttachment(Deck);
    Gallery=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Clerestory"));
    Gallery->SetupAttachment(Deck);
    for(UProceduralMeshComponent* Part : {Deck.Get(),Arcade.Get(),Gallery.Get()})
    {
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(false);
    }
}

void ADWWhitebox::Setup(UMaterialInterface* Material)
{
    using namespace DWPractice;
    FHall Ground, NearWall, FarWall;
    Ground.Deck();
    Ground.Publish(Deck,Material);
    NearWall.Arcade();
    NearWall.West();
    NearWall.Works();
    NearWall.East();
    NearWall.Publish(Arcade,Material);
    FarWall.Gallery();
    FarWall.Publish(Gallery,Material);
}

void ADWWhitebox::Animate(float CameraX,float Time)
{
    // Keep doorways, hazards and the near wall fixed to gameplay coordinates.
    // Only the distant clerestory shifts, within the causeway's boundaries.
    Gallery->SetRelativeLocation(FVector(FMath::Clamp(CameraX*.35f,-700.f,700.f),0.,0.));
}
