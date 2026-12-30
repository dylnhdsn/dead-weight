#include "DWRelics.h"
#include "DWBlender.h"

#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace DWEnamel
{
using V = FVector2D;
using C = uint32;
constexpr C Dark = 0x201820, Slate = 0x49313a, Brass = 0x965432, Gold = 0xe8a543;
constexpr C Lemon = 0xffde79, Pearl = 0xfff8de, Fire = 0xff662e, Blood = 0xbd3727;

static V Ray(double Theta)
{
    return V(FMath::Cos(Theta),FMath::Sin(Theta));
}

static double Loop(double A) { return A-FMath::FloorToDouble(A); }

struct FRelief
{
    TArray<FVector>& P;
    TArray<FColor>& K;
    double Plane = 0.;

    FVector Corner(V A, double D) const
    {
        const double Y=Plane+D;
        return FVector(A.X,Y,A.Y-Y*.30573);
    }
    void Tri3(FVector A,FVector B,FVector D,C Hue,float Value=1.f)
    {
        FLinearColor Color=FLinearColor::FromSRGBColor(FColor((Hue>>16)&255,(Hue>>8)&255,Hue&255));
        Color.R*=Value; Color.G*=Value; Color.B*=Value;
        const FColor RGB=Color.ToFColor(false);
        P.Add(A); P.Add(B); P.Add(D);
        K.Add(RGB); K.Add(RGB); K.Add(RGB);
    }
    void Tri(V A,V B,V D,double Z,C Hue,float Value=1.f)
    {
        Tri3(Corner(A,Z),Corner(B,Z),Corner(D,Z),Hue,Value);
    }
    void Quad(V A,V B,V D,V E,double Z,C Hue,float Value=1.f)
    {
        Tri(A,B,D,Z,Hue,Value);
        Tri(A,D,E,Z,Hue,Value);
    }
    void Band(V A,V B,double W,double Z,C Hue,float Value=1.f)
    {
        const V Side=V(A.Y-B.Y,B.X-A.X).GetSafeNormal()*(W*.5);
        Quad(A+Side,B+Side,B-Side,A-Side,Z,Hue,Value);
    }
    void Gem(V O,double W,double H,double Z,C Hue,float Value=1.f)
    {
        const V R(W,0.), U(0.,H);
        Tri3(Corner(O-U,Z),Corner(O+U,Z),Corner(O-R,Z+W*.24),Hue,Value);
        Tri3(Corner(O-U,Z),Corner(O+U,Z),Corner(O+R,Z+W*.24),Hue,.54f*Value);
    }
    void Hoop(V O,double R,double Start,double Delta,double W,double Z,C Hue)
    {
        for(int i=0;i<32;++i)
            Band(O+Ray(Start+Delta*i/32.)*R, O+Ray(Start+Delta*(i+1)/32.)*R,W,Z,Hue);
    }
    void FloorRing(double R,double Width,double Z,C Hue,float Value)
    {
        for (int i=0;i<48;++i)
        {
            const double A=i*(UE_DOUBLE_PI/24.);
            const V U=Ray(A), D=Ray(A+UE_DOUBLE_PI/24.);
            auto Edge=[Z](V N,double S){ return FVector(N.X*S,N.Y*S,Z); };
            Tri3(Edge(U,R),Edge(D,R),Edge(D,R-Width),Hue,Value);
            Tri3(Edge(U,R),Edge(D,R-Width),Edge(U,R-Width),Hue,Value);
        }
    }
    void Plinth(double X,double Base,double W,double H,double Z,C Hue)
    {
        V A(X-W*.5,Base), R(W,0.), U(0.,H);
        Quad(A,A+R,A+R+U,A+U,Z,Hue);
        Quad(A,A+U,A+U+V(3.,0.),A+V(3.,0.),Z-1.,Hue,1.8f);
        Quad(A+R,A+R+U,A+R+U-V(5.,0.),A+R-V(5.,0.),Z-1.,Hue,.45f);
        const V Cap=V(0.,FMath::Min(3.,W*.16));
        Tri3(Corner(A+U,Z), Corner(A+U+R,Z), Corner(A+U+R+Cap,Z+9.),Hue,1.65f);
        Tri3(Corner(A+U,Z), Corner(A+U+R+Cap,Z+9.), Corner(A+U+Cap,Z+9.),Hue,1.65f);
    }
    void Coffer(double Time)
    {
        // Convex lid, iron corner straps and a gold seam visible at combat distance.
        Plane=-11.;
        Plinth(0.,1.,62.,25.,0.,Slate);
        Plinth(0.,0.,66.,5.,-2.,Brass);
        for (double S : {-1.,1.})
        {
            Plinth(S*26.,2.,5.,29.,-3.,Gold);
            Band(V(S*4.,21.),V(S*19.,8.),2.,-3.,Brass);
            Band(V(S*4.,6.),V(S*19.,19.),2.,-3.,Brass);
            Gem(V(S*25.,11.),2.,3.,-6.,Pearl);
        }
        Plinth(0.,24.,66.,5.,-5.,Gold);
        const float Pulse=.90f+.30f*FMath::Sin(float(Time)*5.f);
        Band(V(-31.,26.),V(31.,26.),1.9,-7.,Pearl,Pulse);
        Quad(V(-31.,29.),V(-23.,40.),V(23.,40.),V(31.,29.),0.,Brass);
        Quad(V(-23.,40.),V(-17.,45.),V(17.,45.),V(23.,40.),0.,Gold);
        for(double S : {-1.,1.})
        {
            Band(V(S*27.,29.),V(S*19.,42.),4.,-3.,Gold);
            Band(V(S*17.,30.),V(S*12.,41.),2.,-3.,Dark);
        }
        Gem(V(0.,24.),12.,14.,-10.,Dark);
        Gem(V(0.,24.),9.,11.,-11.,Gold);
        Gem(V(0.,24.),4.,7.,-12.,Pearl,Pulse);
        LootLight(Time);
    }
    void LootLight(double Time)
    {
        Plane=-11.;
        const float Pulse=.90f+.30f*FMath::Sin(float(Time)*5.f);
        const V Rune(0.,69.+FMath::Sin(Time*3.5)*3.);
        Gem(Rune,13.,19.,-9.,Dark);
        Gem(Rune,10.,16.,-11.,Lemon,Pulse);
        Gem(Rune,6.,11.,-12.,Brass);
        Gem(Rune,3.,7.,-13.,Pearl);
        for(int i=0;i<7;++i)
        {
            double U=Loop(Time*.47+i*.39);
            const double Size=2.2*FMath::Sin(UE_DOUBLE_PI*U);
            Gem(V(FMath::Sin(i*5.1+Time)*28.,39.+U*48.),Size,Size*2.,-15.,Lemon);
        }
    }
    void Gate(double Time,double Charge)
    {
        // The gate stands behind the fighters. Only the rings travel around their feet.
        Plane=66.;
        const float Pulse=.83f+float(Charge)*.8f+.14f*FMath::Sin(float(Time)*4.f);
        for(double S : {-1.,1.})
        {
            const double X=S*73.;
            Plinth(X,2.,37.,13.,0.,Slate);
            Plinth(X,14.,30.,8.,-2.,Brass);
            Plinth(X,22.,22.,132.,0.,Dark);
            Plinth(X,29.,16.,111.,-2.,Brass);
            Plinth(X,32.,10.,105.,-4.,Dark);
            Band(V(X,35.),V(X,134.),2.3,-5.,Gold);
            Band(V(X,35.),V(X,35.+99.*Charge),3.,-6.,Pearl);
            Plinth(X,137.,26.,13.,-1.,Slate);
            Plinth(X,149.,32.,6.,-3.,Gold);
            Gem(V(X,146.),9.,16.,-7.,Lemon);
            Gem(V(X,146.),5.,10.,-8.,Dark);
            Gem(V(X,167.),10.,26.,1.,Brass);
            Gem(V(X,177.),5.,21.,-3.,Gold);
            Band(V(S*60.,2.),V(S*60.,154.),3.,-6.,Lemon,Pulse);
            Band(V(S*54.,4.),V(S*54.,151.),1.5,-6.,Gold,Pulse);
            // Two lancets meet in a pointed vault.
            auto Arch=[S](double U){return V(S*70.*(1.-U*U),151.+85.*U);};
            for(int i=0;i<16;i++)
            {
                const V A=Arch(i/16.), B=Arch((i+1)/16.);
                Band(A,B,23.,0.,Dark);
                Band(A,B,16.,-2.,i%2 ? Brass : Slate);
                Band(A,B,3.,-4.,Gold);
                Band(A-V(S*10.,0.),B-V(S*10.,0.),3.,-5.,Lemon,Pulse);
                Band(A+V(S*10.,0.),B+V(S*10.,0.),2.,-5.,Gold);
                if (i%4==1) Gem(A,5.,8.,-6.,Gold);
            }
            Gem(V(S*46.,213.),4.,14.,-6.,Gold);
            Gem(V(S*46.,216.),1.8,6.,-7.,Pearl);
        }
        Gem(V(0.,238.),18.,33.,-7.,Brass);
        Gem(V(0.,238.),12.,27.,-9.,Lemon);
        Gem(V(0.,238.),7.,17.,-10.,Dark);
        Gem(V(0.,238.),4.,10.,-11.,Pearl,Pulse);
        Portal(Time,Charge,false);
    }
    void Portal(double Time,double Charge,bool Sculpted)
    {
        Plane=Sculpted ? 42. : 66.;
        const float Pulse=.83f+float(Charge)*.8f+.14f*FMath::Sin(float(Time)*4.f);
        FloorRing(86.,3.,6.,Gold,Pulse);
        FloorRing(78.,1.4,6.1,Pearl,Pulse);
        FloorRing(21.+56.*Loop(Time*.45),2.,6.4,Lemon,Pulse*.65f);
        // Leave the three suspended bells of the sculpted arch unobstructed.
        const V Eye(0.,Sculpted?119.:173.);
        Hoop(Eye,29.,0.,UE_DOUBLE_PI*2.,2.,-11.,Gold);
        Hoop(Eye,32.,UE_DOUBLE_PI*.5,UE_DOUBLE_PI*2.*Charge,4.,-13.,Pearl);
        for(int i=0;i<8;++i)
            Gem(Eye+Ray(Time*.31+i*.25*UE_DOUBLE_PI)*23.,1.8,3.5,-14.,Lemon);
        Gem(Eye,11.,21.,-15.,Gold);
        Gem(Eye,7.,16.,-16.,Dark);
        Gem(Eye,4.,10.,-17.,Pearl,Pulse);
        // Curling streaks of gold mist ride up the arch.
        for(int i=0;i<44;++i)
        {
            const double U=Loop(Time*(.33+i%3*.04+Charge*.22)+.618*i);
            const double X=FMath::Sin(i*5.63+Time*.91)*(52.-16.*U);
            const double Radius=(1.-U)*(.8+(i%5)*.47+Charge*1.6);
            const V O(X,U*153.+3.);
            Gem(O,Radius,Radius*(1.5+Charge),-15.,i%3 ? Lemon : Pearl,Pulse);
            if(i%2==0)
                Tri(O+V(-Radius,0.),O+V(Radius,0.),O+V(-X*.31,27.+Charge*51.),-12.,Gold,Pulse);
        }
    }
    void Bolt(double Time)
    {
        Plane=-43.;
        for(int i=0;i<7;++i)
        {
            const double Trail=Loop(Time*4.+i*.618);
            const double H=FMath::Sin(i*2.61+Time*8.)*9.;
            const V Tip(-Trail*22.,H);
            Tri(Tip+V(0.,2.),Tip-V(0.,2.),Tip-V(34.+i*3.,H*.6),i, i%2 ? Fire : Gold);
        }
        Tri(V(18.,0.),V(-26.,13.),V(-19.,-12.),-3.,Blood);
        Tri(V(16.,0.),V(-19.,9.),V(-16.,-7.),-4.,Fire);
        Tri(V(13.,0.),V(-4.,6.),V(-48.,0.),-5.,Lemon);
        Tri(V(13.,0.),V(-4.,-6.),V(-48.,0.),-5.,Gold);
        Band(V(-29.,0.),V(15.,0.),2.,-7.,Pearl);
        Gem(V(1.,0.),6.,11.,-8.,Pearl);
    }
    void Pillar(double Time,double Phase)
    {
        Plane=-46.;
        const double Flare=FMath::Sin(UE_DOUBLE_PI*FMath::Sqrt(Phase));
        const double Height=FMath::Min(1.,.10+Phase*4.5);
        const double Lift=Phase*Phase*130.;
        FloorRing(31.+Phase*35.,6.*Flare,3.,Fire,1.f);
        FloorRing(24.+Phase*35.,3.*Flare,3.3,Lemon,1.f);
        for(int i=0;i<17;++i)
        {
            const double Frac=(i-8.)*.125, X=Frac*59.;
            const double H=Height*(255.-144.*FMath::Abs(Frac)+FMath::Sin(i*6.68+Time*19.)*17.);
            const double W=(9.+i%4)*Flare;
            const V A(X,Lift), Peak(X*1.35,H);
            Tri(A-V(W,0.),A+V(W,0.),Peak,1.,i%2?Fire:Blood);
            Tri(A-V(W*.7,0.),A+V(W*.7,0.),Peak-V(0.,17.*Height),-2.,i%3?Gold:Lemon);
            Tri(A-V(W*.33,0.),A+V(W*.33,0.),Peak-V(0.,50.*Height),-3.,Pearl);
            const double Spark=Loop(i*.683+Phase*1.5);
            Gem(V(X*1.2,Spark*Height*265.),Flare*3.,Flare*12.,-10.,Lemon);
        }
        Gem(V(0.,Height*126.),24.*Flare,114.*Flare,-11.,Pearl);
        Gem(V(0.,Height*126.),59.*Flare,9.*Flare,-12.,Pearl);
    }
};
}

ADWRelics::ADWRelics()
{
    PrimaryActorTick.bCanEverTick = false;
    Model=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Enamel"));
    SetRootComponent(Model);
    Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Model->SetGenerateOverlapEvents(false);
    Model->SetCanEverAffectNavigation(false);
    Model->SetCastShadow(false);
}

void ADWRelics::Setup(UMaterialInterface* Material, int32 Kind)
{
    Design=Kind;
    if((Kind==0 || Kind==1) && DWAttachBlender(this,Material,Kind==1 ? 1 : 2))
    {
        // The old root remains the transform anchor, hidden without affecting
        // either the imported solid or the animated marks in front of it.
        Model=NewObject<UProceduralMeshComponent>(this);
        AddInstanceComponent(Model);
        Model->SetupAttachment(GetRootComponent());
        Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Model->SetGenerateOverlapEvents(false);
        Model->SetCastShadow(false);
        Model->SetCanEverAffectNavigation(false);
        Model->RegisterComponent();
    }
    Model->SetMaterial(0,Material);
    Animate(0,0);
}

void ADWRelics::Animate(float Time,float Progress)
{
    Points.Reset();
    Colors.Reset();
    DWEnamel::FRelief F{Points,Colors};
    const double Phase=FMath::Clamp(double(Progress),0.,1.);
    switch(Design)
    {
        case 1:
            if(Model.Get()==GetRootComponent()) F.Gate(Time,Phase);
            else F.Portal(Time,Phase,true);
            break;
        case 2: F.Bolt(Time); break;
        case 3: F.Pillar(Time,Phase); break;
        default:
            if(Model.Get()==GetRootComponent()) F.Coffer(Time);
            else F.LootLight(Time);
            break;
    }
    if (LastCount!=Points.Num())
    {
        LastCount=Points.Num();
        Faces.Reset(LastCount);
        for(int32 i=0;i<LastCount;++i) Faces.Add(i);
        UVs.Reset(LastCount);
        for(const FVector& P : Points)
            UVs.Emplace(P.X/384., (P.Z+P.Y*.30573)/384.);
        Model->CreateMeshSection(0,Points,Faces,{},UVs,Colors,{},false);
    }
    else Model->UpdateMeshSection(0,Points,{},UVs,Colors,{});
}
