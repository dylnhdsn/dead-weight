#include "DWMannequin.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "ProceduralMeshComponent.h"

// The review rig is an optional local asset. Release builds with no approved
// source data keep the standard opponent and training skeleton intact.
void ADWMannequin::LoadCharacter()
{
    if(!FPackageName::DoesPackageExist(TEXT("/Game/Weathered/SK_Weathered"))) return;
    auto* Mesh=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Weathered/SK_Weathered.SK_Weathered"));
    if(!Mesh) return;
    for(const TCHAR* Name:{TEXT("Idle"),TEXT("Walk"),TEXT("Jab"),TEXT("Overhead"),TEXT("Low"),TEXT("Guard"),TEXT("Hit"),TEXT("Death"),TEXT("Jump")})
    {
        FString Path=FString::Printf(TEXT("/Game/Weathered/Animations/A_SmartRigArmature_%s"),Name);
        if(!FPackageName::DoesPackageExist(Path)) return;
        auto* Clip=LoadObject<UAnimSequence>(nullptr,*(Path+TEXT(".A_SmartRigArmature_")+Name));
        if(!Clip || Clip->GetSkeleton()!=Mesh->GetSkeleton()) return;
        Motions.Add(Clip);
    }
    Character=NewObject<USkeletalMeshComponent>(this);
    Character->SetupAttachment(Body);
    Character->SetCastShadow(false);
    Character->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Character->SetSkeletalMeshAsset(Mesh);
    Character->SetAnimationMode(EAnimationMode::AnimationSingleNode);
    Character->RegisterComponent();
    auto* Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Weathered/M_Weathered.M_Weathered"));
    if(!Character->CreateDynamicMaterialInstance(0,Surface)) {
        Character->DestroyComponent(); Character=nullptr;
        UE_LOG(LogTemp,Warning,TEXT("DW Weathered material unavailable. Using whitebox."));
        return;
    }
    Character->SetComponentTickEnabled(false);
    UE_LOG(LogTemp,Display,TEXT("DW Weathered equipped with %d clips"),Motions.Num());
}

FVector ADWMannequin::Grip(const FName& Name) const
{
    return Character->GetSocketTransform(Name,RTS_Actor).GetLocation();
}

void ADWMannequin::SampleCharacter(int Facing,int Action,double Phase,float Time,float Speed,float Flash,double Height,double Bulk)
{
    const int IDs[]={0,2,3,4,2,3,2,5,5,6,7,8,8,6,5,5,8};
    int ID=Action==0 && Speed>0?1:IDs[FMath::Clamp(Action,0,16)];
    float Ratio=Phase;
    const auto* Sequence=Motions[ID].Get();
    if(ID<=1) Ratio=FMath::Fmod(Time,FMath::Max(Sequence->GetPlayLength(),.01f))/FMath::Max(Sequence->GetPlayLength(),.01f);
    else if(ID<=4) {
        float Contact=ID==2?5.f/16.f:ID==3?22.f/46.f:10.f/29.f;
        Ratio=Phase<=.35?Contact*Phase/.35:Contact+(1.-Contact)*(Phase-.35)/.65;
    } else if(ID==5) Ratio=.68f;
    else if(ID==6) Ratio=FMath::Max(.18f,Ratio);
    if(ActiveMotion!=ID) {
        Character->SetAnimation(Motions[ID]);
        Character->SetPlayRate(0); ActiveMotion=ID;
    }
    const float Compress=(Action==8 || Action==14 || Action==15)?.76f:1.f;
    Character->SetRelativeScale3D(FVector(Facing*Bulk,1.,Height*Compress));
    Character->SetPosition(FMath::Clamp(Ratio,0.f,1.f)*Sequence->GetPlayLength(),false);
    Character->TickAnimation(0.f,false);
    Character->RefreshBoneTransforms();
    const FVector Tones[]={FVector(1.2,1.13,1.1),FVector(1),FVector(.82,.7,.65),FVector(.69,.53,.42)};
    Character->SetVectorParameterValueOnMaterials(TEXT("Tint"),Tones[SkinIndex]);
    Character->SetScalarParameterValueOnMaterials(TEXT("HitFlash"),Flash);
}
