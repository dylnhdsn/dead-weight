#include "DWBlender.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"

#include <charconv>

namespace DWBlender
{
// A deliberately small interchange format. Blender exports positions in the
// game's own axes, in cm, with point sRGB colors and triangulated faces.
struct FExport
{
    TArray<FVector> Positions;
    TArray<FVector2D> UVs;
    TArray<FColor> Colors;
    TArray<int32> Indices;
};

static bool Space(char C)
{
    return C==' ' || C=='\t' || C=='\r';
}

struct FLine
{
    const char* Cursor;
    const char* End;

    void Skip()
    {
        while(Cursor < End && Space(*Cursor)) ++Cursor;
    }

    template<class T>
    bool Read(T& Value)
    {
        Skip();
        if(Cursor < End && *Cursor=='+') ++Cursor;
        const auto Parsed=std::from_chars(Cursor,End,Value);
        if(Parsed.ec!=std::errc{}) return false;
        Cursor=Parsed.ptr;
        return true;
    }

    bool ReadVertex(FExport& Mesh, bool Floor)
    {
        double V[6];
        for(double& Part : V)
        {
            if(!Read(Part) || !FMath::IsFinite(Part) || FMath::Abs(Part)>100000.) return false;
        }
        const double Scale=FMath::Max3(V[3],V[4],V[5])>1.001 ? 1. : 255.;
        auto Byte=[Scale](double C)
        {
            return uint8(FMath::Clamp(FMath::RoundToInt(C*Scale),0,255));
        };
        const FColor Color(Byte(V[3]),Byte(V[4]),Byte(V[5]));
        Mesh.Colors.Add(FLinearColor::FromSRGBColor(Color).ToFColor(false));
        Mesh.Positions.Emplace(V[0],V[1],V[2]);
        const double Span=Floor?620.:384.;
        Mesh.UVs.Emplace(V[0]/Span,(V[2]+V[1]*(Floor?.42:.30573))/Span);
        return true;
    }

    bool ReadTriangle(FExport& Mesh)
    {
        for(int32 J=0;J<3;++J)
        {
            int32 I;
            if(!Read(I) || I==0) return false;
            I=I<0 ? Mesh.Positions.Num()+I : I-1;
            if(!Mesh.Positions.IsValidIndex(I)) return false;
            Mesh.Indices.Add(I);
            // Optional UV and normal indices are irrelevant for M_Ink.
            if(Cursor < End && *Cursor=='/')
                while(Cursor < End && !Space(*Cursor)) ++Cursor;
        }
        Skip();
        return Cursor==End || *Cursor=='#';
    }
};

static bool Load(const FString& Name,bool Floor,FExport& Mesh)
{
    // UFS reads work in the editor and in cooked projects with Models staged.
    const FString Path=FPaths::Combine(FPaths::ProjectContentDir(),TEXT("Models"),Name);
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*Path) || Bytes.IsEmpty()) return false;

    const char* Pos=reinterpret_cast<const char*>(Bytes.GetData());
    const char* Limit=Pos+Bytes.Num();
    if(Bytes.Num()>=3 && Bytes[0]==0xef && Bytes[1]==0xbb && Bytes[2]==0xbf) Pos+=3;
    while(Pos<Limit)
    {
        const char* Start=Pos;
        while(Pos<Limit && *Pos!='\n') ++Pos;
        FLine Line{Start,Pos};
        if(Pos<Limit) ++Pos;
        Line.Skip();
        if(Line.End-Line.Cursor<2 || !Space(Line.Cursor[1])) continue;
        const char Kind=*Line.Cursor++;
        if(Kind=='v' && !Line.ReadVertex(Mesh,Floor)) return false;
        if(Kind=='f' && !Line.ReadTriangle(Mesh)) return false;
    }
    return Mesh.Indices.Num()>=3;
}
static const FExport& GetSource(int32 Kind)
{
    check(IsInGameThread());
    static const TCHAR* Files[]={TEXT("Tile.obj"),TEXT("Gate.obj"),TEXT("Coffer.obj"),
        TEXT("Quarrel.obj"),TEXT("Mantle.obj"),TEXT("Sword.obj"),TEXT("Shield.obj"),TEXT("Crown.obj")};
    // All caches, portals and players share the same decoded geometry.
    static FExport Sources[UE_ARRAY_COUNT(Files)];
    static bool Attempted[UE_ARRAY_COUNT(Files)]={};
    FExport& Mesh=Sources[Kind];
    if(!Attempted[Kind])
    {
        Attempted[Kind]=true;
        FExport Data;
        if(Load(Files[Kind],Kind==0,Data))
        {
            Mesh=MoveTemp(Data);
            UE_LOG(LogTemp,Display,TEXT("Dead Weight loaded %s (%d triangles)"),Files[Kind],Mesh.Indices.Num()/3);
        }
        else
        {
            UE_LOG(LogTemp,Display,TEXT("Dead Weight using built-in geometry for %s"),Files[Kind]);
        }
    }
    return Mesh;
}

static UProceduralMeshComponent* Component(AActor* Owner,UMaterialInterface* Ink,const FExport& Mesh)
{
    UProceduralMeshComponent* Part=NewObject<UProceduralMeshComponent>(Owner);
    Owner->AddInstanceComponent(Part);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetGenerateOverlapEvents(false);
    Part->SetCanEverAffectNavigation(false);
    Part->SetCastShadow(false);
    Part->SetMaterial(0,Ink);
    Part->CreateMeshSection(0,Mesh.Positions,Mesh.Indices,{},Mesh.UVs,Mesh.Colors,{},false);
    return Part;
}
}

UProceduralMeshComponent* DWLoadAccessory(AActor* Owner, UMaterialInterface* Ink, int32 Index)
{
    if(!Owner || !Ink || Index<0 || Index>=5) return nullptr;
    const auto& Mesh=DWBlender::GetSource(Index+3);
    return Mesh.Indices.IsEmpty()?nullptr:DWBlender::Component(Owner,Ink,Mesh);
}

bool DWAttachBlender(AActor* Owner,UMaterialInterface* Ink,int32 Kind)
{
    if(!Owner || !Owner->GetRootComponent() || !Ink || Kind<0 || Kind>2) return false;
    const auto& Mesh=DWBlender::GetSource(Kind);
    if(Mesh.Indices.IsEmpty()) return false;
    USceneComponent* Root=Owner->GetRootComponent();
    // Keep separate bounds so the renderer can cull distant bridge sections.
    const int32 Copies=Kind==0?6:1;
    for(int32 Index=0;Index<Copies;++Index)
    {
        UProceduralMeshComponent* Part=DWBlender::Component(Owner,Ink,Mesh);
        Part->SetupAttachment(Root);
        // Keep the original bridge fascia and parapet. Stand the gate behind
        // its interaction point so it never masks the channeling character.
        // The Blender file itself puts the dressed stone surface at Z 2–5.
        if(Kind==0) Part->SetRelativeLocation(FVector(Index*1200.-3000.,0.,0.));
        else Part->SetRelativeLocation(FVector(0.,Kind==1?66.:0.,3.));
        Part->RegisterComponent();
    }
    if(Kind!=0) Root->SetVisibility(false,false);
    return true;
}
