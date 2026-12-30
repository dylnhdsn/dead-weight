#include "DWMannequin.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Materials/MaterialInstanceDynamic.h"

#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

#include <initializer_list>

namespace DWStudio
{
using V = FVector;
using Paint = FLinearColor;
static Paint Pigment(uint32 Hex)
{
    return Paint::FromSRGBColor(FColor((Hex>>16)&255,(Hex>>8)&255,Hex&255,255));
}
static V Mix(V A,V B,double U) { return A+(B-A)*U; }
static double Ease(double U)
{
    U=FMath::Clamp(U,0.,1.);
    return U*U*(3.-2.*U);
}
static V Direction(double Degree)
{
    const double R=Degree*UE_DOUBLE_PI/180.;
    return V(FMath::Cos(R),0.,FMath::Sin(R));
}

// Cross sections of a bone. W is the radius in profile, D the depth.
struct FSlice
{
    double U, W, D, Offset = 0., Depth = 0.;
};

struct FStudio
{
    TArray<V>& Vertices;
    TArray<FColor>& Ink;
    double Facing;
    double Height;
    double Roll;
    float Flash;
    double Co=FMath::Cos(Roll*UE_DOUBLE_PI*.5);
    double Si=FMath::Sin(Roll*UE_DOUBLE_PI*.5);

    V World(V P) const
    {
        const double X=Co*P.X+Si*(88.-P.Z);
        const double Z=Co*P.Z+Si*(24.+P.X);
        return V(X*Facing,P.Y,FMath::Max(0.,Z*Height));
    }

    FColor Shade(V N,Paint Color,double Z) const
    {
        const float Key=static_cast<float>(N.X*.42-N.Y*.58+N.Z*.70);
        const float Rim=static_cast<float>(FMath::Max(0.,N.Z*.63-N.X*.74+N.Y*.23));
        const float Light=.15f+.68f*FMath::Max(0.f,Key)+(Key>.26f?.21f:0.f);
        const float Floor=static_cast<float>(.65+.35*FMath::Clamp(Z/42.,0.,1.));
        const float Shine=Rim*Rim*Rim*.40f+FMath::Max(0.f,Key-.972f)*4.2f;
        Paint RGB(Color.R*Light+Shine,Color.G*(Light+.022f)+Shine*.97f,Color.B*(Light+.068f)+Shine*.93f);
        RGB=RGB*(Floor*(1.f-Flash))+Paint(1.f,.88f,.68f)*Flash;
        RGB.A=1.f;
        return RGB.ToFColor(false);
    }

    // Four unique vertices per face preserve the hard planes at any distance.
    void Face(V A,V B,V C,V D,Paint Color)
    {
        const V Normal=((C-A)^(D-B)).GetSafeNormal()*Facing;
        const FColor K=Shade(Normal,Color,(A.Z+C.Z)*.5);
        Vertices.Add(A); Vertices.Add(B); Vertices.Add(C); Vertices.Add(D);
        Ink.Add(K); Ink.Add(K); Ink.Add(K); Ink.Add(K);
    }

    void Shell(V A,V B,Paint Color,std::initializer_list<FSlice> Rows,int Sides=10)
    {
        const V Axis=(B-A).GetSafeNormal();
        const V X=((FMath::Abs(Axis.Y)<.98?V(0,1,0):V(0,0,1))^Axis).GetSafeNormal();
        const V Y=Axis^X;
        V Rings[2][16];
        int I=0;
        for(const FSlice& R:Rows)
        {
            V* Edge=Rings[I%2];
            const V O=Mix(A,B,R.U)+X*R.Offset+Y*R.Depth;
            for(int J=0;J<Sides;++J)
            {
                const double Radians=2.*UE_DOUBLE_PI*J/Sides;
                Edge[J]=World(O+X*(R.W*FMath::Cos(Radians))+Y*(R.D*FMath::Sin(Radians)));
            }
            if (I)
            {
                V* Prev=Rings[1-I%2];
                for(int J=0;J<Sides;++J)
                {
                    const int Next=(J+1)%Sides;
                    Face(Prev[J],Prev[Next],Edge[Next],Edge[J],Color);
                }
            }
            ++I;
        }
    }
    void Ball(V O,double W,double D,double H,Paint C,int Sides=8)
    {
        Shell(O-V(0,0,H),O+V(0,0,H),C,
              {{0,0,0},{.13,.7*W,.7*D},{.47,W,D},{.8,.83*W,.83*D},{1,0,0}},Sides);
    }
    void Tube(V A,V B,double R,double End,Paint C,int Sides=8)
    {
        Shell(A,B,C,{{0,0,0},{0,R,R},{1,End,End},{1,0,0}},Sides);
    }

    // The two long edges are folded independently. Tension changes with travel.
    void Silk(V Start,double Length,double Width,double Rise,double Time,Paint Red)
    {
        V U=Start, L=Start-V(0,0,Width), Spine=Start-V(0,2,Width*.4);
        for(int I=1;I<=15;++I)
        {
            const double T=I/15.;
            const double Flap=FMath::Sin(8.*T-Time*5.);
            V O=Start+V(-Length*T*(1.-Roll),6.*T*FMath::Cos(T*7.-Time*5.),
                        Rise*T-11.*FMath::Sin(T*UE_DOUBLE_PI)+T*Flap*9.+Roll*50.*T);
            V B=O+V(I==15?12.:0.,Flap*2.,-Width*(1.-T*.45));
            V M=Mix(O,B,.42)+V(0.,-2.-T*Flap*2.,0.);
            Face(World(U),World(O),World(M),World(Spine),Red);
            Face(World(Spine),World(M),World(B),World(L),Red*.72f);
            U=O; L=B; Spine=M;
        }
    }
};

// Analytic two-link IK, with a pole to keep elbows and knees bending naturally.
static V Hinge(V A,V B,V Pole,double Length)
{
    const V D=B-A, Axis=D.GetSafeNormal();
    const V Out=(Pole-Axis*(Axis|Pole)).GetSafeNormal();
    const double Rise=FMath::Sqrt(FMath::Max(0.,Length*Length-.25*D.SizeSquared()));
    return (A+B)*.5+Out*Rise;
}
}

ADWMannequin::ADWMannequin()
{
    PrimaryActorTick.bCanEverTick=false;
    Body=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("TrainingModel"));
    SetRootComponent(Body);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetGenerateOverlapEvents(false);
    Body->SetCanEverAffectNavigation(false);
    Body->SetCastShadow(false);
}

void ADWMannequin::Setup(UMaterialInterface* Material,int32 Style)
{
    Form=Style;
    DyeIndex=Style==1?1:0;
    Body->SetMaterial(0,Material);
    if(Style==0 && !FParse::Param(FCommandLine::Get(),TEXT("DWWhitebox"))) LoadCharacter();
    Pose(1,0,0,0,0,0);
}

void ADWMannequin::Customize(int32 Dye,int32 Skin,int32 Build)
{
    DyeIndex=FMath::Clamp(Dye,0,3);
    SkinIndex=FMath::Clamp(Skin,0,3);
    Shape=FMath::Clamp(Build,0,3);
}

void ADWMannequin::Pose(int32 Facing,int32 Action,float Phase,float Time,float Speed,float Flash)
{
    using namespace DWStudio;
    Points.Reset();
    Colors.Reset();
    const bool NPC=Form>=2;
    const bool Large=Form==3;
    const bool Sword=(Gear&4)||Large;
    const bool Shield=(Gear&8)||Large;
    const bool Guard=Action==7||Action==8;
    const bool Strike=Action>=1&&Action<=6;
    const bool Jump=Action==11;
    const double T=FMath::Clamp(double(Phase),0.,1.);
    const double Prep=Ease(T/.20)*(1.-Ease((T-.20)/.15));
    const double Thrust=Ease((T-.20)/.15)*(1.-Ease((T-.46)/.54));
    const double Weight=Strike?Thrust*14.-Prep*11.:0.;
    const double Duck=(Action==8||Action==14||Action==15)?1.:(Action==3?.38*Prep+Thrust:0.);
    const double Slip=(Action==12||Action==16)?FMath::Sin(T*UE_DOUBLE_PI):0.;
    const double Hurt=Action==9||Action==10?1.-Ease(T):0.;
    const double Fall=Action==10?Ease(T/.62):0.;
    const double Breath=2.35*FMath::Sin(Time*3.9+Form*.8);
    const double Run=Action==0?FMath::Clamp(double(Speed),0.,1.):0.;
    const double Beat=Time*12.6+Form;
    const double Step=Run*FMath::Sin(Beat);
    const double Bulk=Large?1.18:(NPC?.9:(Shape==1?.86:(Shape==2?1.13:1.)));
    const double Height=Large?1.08:(NPC?.97:(Shape==3?1.055:1.));

    const Paint White=Pigment(NPC?(Large?0x708295:0x8597a3):0xf3f1e9);
    const Paint Bone=Pigment(NPC?0x586675:0xc7ced0);
    const Paint Mask=Pigment(NPC?0x9baaba:0xfffef6);
    const Paint Rubber=Pigment(0x202733);
    const Paint Graphite=Pigment(0x475163);
    const Paint Steel=Pigment(0xa1b4c0);
    static constexpr uint32 Dyes[]={0xff3219,0x00c4ee,0xa256f3,0xffb318};
    const Paint Team=Pigment(NPC?(Large?0x7e96b0:0x465372):Dyes[DyeIndex]);
    FStudio F{Points,Colors,Facing<0?-1.:1.,Height,Fall,FMath::Clamp(Flash,0.f,1.f)};

    V Hip(-7.+Weight*.52,0.,92.+Breath*.41-Duck*40.-Run*(5.-2.*FMath::Cos(Beat*2.))-Slip*11.);
    const double Lean=Weight*1.08+Run*12.+Duck*9.+Slip*18.-Hurt*37.;
    V Chest=Hip+V(12.+Lean,0.,51.+Breath*.59-Duck*13.-FMath::Abs(Lean)*.19);
    V Neck=Chest+V(7.+Lean*.13,0.,12.-Duck*4.);
    V Head=Neck+V(7.+Lean*.10,0.,17.-Duck*3.);
    V RearShoulder=Chest+V(-13.*Bulk,-17.*Bulk,0.);
    V LeadShoulder=Chest+V(13.*Bulk,17.*Bulk,0.);
    V RearFoot(-53.+Run*47.+Step*48.+Slip*21.,-16.,9.+FMath::Max(0.,FMath::Cos(Beat))*Run*23.);
    V LeadFoot(43.-Run*35.-Step*48.+Weight*.69,16.,9.+FMath::Max(0.,-FMath::Cos(Beat))*Run*23.);
    V Hand=Chest+V(-16.-Step*15.,-32.,-52.+Duck*16.+Step*9.);
    V Off=Chest+V(58.+Step*8.,8.,-10.+Breath-Duck*5.);
    double Angle=(Sword?-16.:-8.)+Breath*1.9-Step*12.;
    if (Strike)
    {
        V Wind=Chest+V(-44.,-32.,-25.);
        V Hit=Chest+V(58.,-24.,-5.);
        double BackAngle=22.,EndAngle=1.;
        if(Action==2)
        {
            Wind=Chest+V(-31.,-29.,54.);
            Hit=Chest+V(50.,-28.,-16.);
            BackAngle=130.; EndAngle=-16.;
        }
        if(Action==3)
        {
            Wind=Chest+V(-58.,-31.,-15.);
            Hit=Chest+V(49.,-31.,-39.);
            BackAngle=163.; EndAngle=-11.;
        }
        if(Action==4||Action==5)
        {
            Wind=Chest+V(-52.,-29.,-28.);
            Hit=Chest+V(-43.,-32.,-37.);
            BackAngle=-132.; EndAngle=-142.;
        }
        if(Action==6) { Hit=Chest+V(48.,-23.,-16.); EndAngle=-66.; }
        Hand=Mix(Mix(Hand,Wind,Prep),Hit,Thrust);
        Angle+=(BackAngle-Angle)*Prep+(EndAngle-Angle)*Thrust;
        Off=Mix(Off,Chest+V(32.,14.,Action==5?51.:-11.),Prep);
        Off=Mix(Off,Chest+(Action>=4?V(79.,4.,Action==5?22.:2.):V(21.,21.,-36.)),Thrust);
        RearShoulder.X+=16.*Thrust;
        LeadShoulder.X-=10.*Thrust;
    }
    if (Guard)
    {
        Hand=Chest+V(31.,-30.,-12.);
        Off=Chest+V(42.,-3.,12.-Duck*16.);
        Angle=78.;
    }
    if (Jump)
    {
        RearFoot+=V(24.,0.,31.);
        LeadFoot+=V(2.,0.,48.);
        Hand+=V(-22.,0.,22.);
        Off+=V(-10.,0.,13.);
        Angle=-132.;
    }
    if (Action==9||Action==10)
    {
        Hand+=V(-43.,0.,29.)*Hurt;
        Off+=V(16.,0.,-34.)*Hurt;
        Angle-=Hurt*117.;
    }
    if (Action==10)
    {
        RearFoot=Mix(RearFoot,V(-10.,-12.,7.),Fall);
        LeadFoot=Mix(LeadFoot,V(14.,12.,5.),Fall);
        Hand=Mix(Hand,V(-14.,-33.,91.),Fall);
        Off=Mix(Off,V(26.,11.,128.),Fall);
        Angle=Angle*(1.-Fall)-90.*Fall;
    }
    if (Action==12||Action==16)
    {
        Hand+=V(-27.,0.,22.)*Slip;
        Angle-=124.*Slip;
        Off+=V(-13.,0.,Action==16?42.:18.)*Slip;
    }
    if(Action==13) { Hand=Chest+V(-74.,-27.,7.); Off=Chest+V(80.,7.,9.); Angle=169.; }
    if(Action==15) { Hand=Chest+V(38.,-26.,-56.); Off=Chest+V(41.,11.,-44.); Angle=10.; }

    auto Leg=[&](V Ankle,double Side)
    {
        const V Root=Hip+V(9.*Side,10.*Side,-5.);
        const V Knee=Hinge(Root,Ankle,V(1.,Side*(Side<0?2.3:1.1),-.12),46.);
        const double W=Bulk*11.6;
        F.Ball(Root,W,W,W,Rubber);
        F.Shell(Root,Knee,White,{{-.06,0,0},{.02,W*.89,W*.87},{.24,W*1.19,W*.99,-1.5},
                {.48,W*1.13,W*.93,-2.},{.69,W*.88,W*.78,-1.8},{.91,W*.66,W*.62},{.96,0,0}},12);
        F.Ball(Knee,8.,7.7,8.1,Rubber,10);
        F.Ball(Knee+V(5.,Side*2.,1.),5.4,6.4,7.4,Bone);
        F.Shell(Knee,Ankle,White,{{.04,0,0},{.105,W*.69,W*.62},{.27,W*.86,W*.74,2.2},
            {.48,W*.73,W*.6,1.9},{.78,W*.44,W*.39,.4},{.91,W*.43,W*.44},{.95,0,0}},12);
        F.Ball(Ankle,5.5,5.6,6.,Rubber);
        const V Forward=V(Side<0?.62:1., Side<0?-.79:.12,0.).GetSafeNormal();
        const V Base=Ankle-V(0,0,6.);
        const V Toe=Base+Forward*20.;
        F.Shell(Base-Forward*6.,Toe,Bone,{{0,0,0},{.05,2.6,5.1},{.32,3.,6.},{.72,2.5,7.6},
                {.96,2.,6.5},{1.,0,0}});
        F.Shell(Ankle-Forward*5.,Toe,White,{{0,0,0},{.09,5.,5.3},{.29,6.,5.7},{.70,4.3,7.5},
                {.86,3.1,7.1},{.9,0,0}});
        for (int I=0;I<5;++I)
        {
            const V Across(-Forward.Y,Forward.X,0.);
            const V P=Toe+Across*((I-2.)*2.72*Side)-Forward*(1.+I*.78)+V(0,0,1.1);
            F.Shell(P-Forward*2.8,P+Forward*(4.7-I*.39),White,{{0,1.8,1.35},
                    {.62,2.1,1.45},{.86,1.7,1.12},{1,0,0}},6);
        }
    };
    Leg(LeadFoot,1.);
    Leg(RearFoot,-1.);

    const double R=Bulk;
    F.Shell(Hip-V(0.,0.,16.),Hip+V(0.,0.,9.),Graphite,{{0,0,0},{.18,13.,14.*R},{.6,18.,19.*R},{1,14.,14.*R}},12);
    F.Shell(Hip,Chest,Rubber,{{0,16.,15.*R},{.48,15.,14.*R},{1,17.,18.*R}},12);
    for(int I=0;I<3;++I)
    {
        const V O=Mix(Hip,Chest,.05+.155*I);
        F.Shell(O,O+(Chest-Hip)*.15,I%2?Bone:White,
                {{0,13.+I,13.*R},{.65,15.+I,15.*R},{1.,15.+I,14.*R}},12);
    }
    F.Shell(Hip,Chest,White,{{.38,11.,13.*R},{.5,17.,18.*R},{.68,20.,22.*R,-1.},
               {.89,21.,21.*R,-1.},{1.,19.,18.*R},{1.16,9.,9.*R,3.},{1.17,0,0}},14);
    for(double S : {-1.,1.})
    {
        const V Pec=Chest+V(10.+S*4.,-7.+S*9.*R,-8.);
        F.Shell(Pec-V(0.,0.,9.),Pec+V(2.,1.,11.),White,
            {{0,0,0},{.15,8.,10.*R},{.44,11.,12.*R},{.8,8.,10.*R},{1,0,0}},10);
        F.Tube(Chest+V(13.*S,14.*S,0.),Neck,7.*R,7.,White);
    }
    F.Tube(Chest,Head,8.,7.,Rubber,10);

    // Sash, collar and two separate moving tails.
    F.Shell(Hip-V(0,0,2.),Hip+V(1.,0.,9.),Rubber,
            {{0,18.,18.*R},{.23,18.2,18.*R},{1,16.6,17.*R}},14);
    F.Shell(Hip,Hip+V(1.,0.,7.),Team,{{0,18.7,18.6*R},{1,17.4,17.7*R}},14);
    F.Silk(Neck+V(-6.,-4.,5.),102.+Run*29.,14.5,-18.+Run*18.,Time,Team);
    F.Silk(Neck+V(-6.,-3.,2.),75.+Run*19.,7.,-40.+Run*21.,Time+.34,Team);
    F.Shell(Neck-V(3.,0.,11.),Neck+V(2.,0.,7.),Team,{{0,11.,11.},{.20,16.,14.},
            {.49,14.,14.},{.66,15.,14.},{.98,12.,11.},{1,9.,9.}},12);

    // Continuous ceramic face and a slim recessed hinge at the jaw.
    F.Shell(Head-V(0,0,13.),Head+V(0,0,14.),Rubber,{{0,1.,1.},{.2,8.,8.},{.58,10.,10.},{1,0,0}},12);
    F.Shell(Head-V(0,0,14.),Head+V(0,0,14.),Mask,{{0,0,0,6.},{.085,5.,5.,6.},
            {.29,9.,8.2,3.},{.55,12.2,9.8,.7},{.76,11.8,9.3,-1.},{.91,8.,7.5,-1.4},{1,0,0,-1.2}},14);
    F.Ball(Head+V(-1.,-9.,-1.),2.7,1.3,3.9,Bone);
    F.Ball(Head+V(-1.,-10.,-1.),1.45,.64,2.1,Graphite);

    auto Arm=[&](V Root,V Fist,double Side)
    {
        const double W=9.*R;
        const V Elbow=Hinge(Root,Fist,V(-.52,Side*1.1,-1.),34.);
        F.Ball(Root,W*1.45,W*1.32,W*1.4,White,12);
        F.Shell(Root,Elbow,White,{{.16,0,0},{.22,W*.97,W*.96},{.46,W*1.04,W*.89},
                 {.72,W*.92,W*.8,-1.},{.9,W*.66,W*.67},{.94,0,0}});
        F.Ball(Elbow,6.6,6.6,6.8,Rubber);
        F.Shell(Elbow,Fist,White,{{.05,0,0},{.12,W*.76,W*.74},{.30,W*.97,W*.84},
                 {.51,W*.81,W*.76},{.81,W*.54,W*.55},{.9,0,0}});
        F.Tube(Mix(Elbow,Fist,.56),Mix(Elbow,Fist,.87),6.8*R,5.6*R,Team,10);
        for(int I=0;I<3;++I)
        {
            const double U=.60+I*.096;
            F.Tube(Mix(Elbow,Fist,U),Mix(Elbow,Fist,U+.042),R*(7.1-I*.42),R*(7.25-I*.42),Team*1.26f,10);
        }
        F.Ball(Fist,7.8,6.1,7.5,Rubber,10);
        F.Ball(Fist-V(1.,0.,-1.),6.8,6.3,6.2,Bone,10);
        for(int I=0;I<4;++I)
        {
            const V Knuckle=Fist+V(4.8-I*.32,-1.,5.-3.2*I);
            F.Shell(Knuckle-V(0.,4.6,0.),Knuckle+V(1.,5.,0.),White,
                  {{0,0,0},{.18,1.76,2.68},{.70,1.58,2.75},{1,0,0}},7);
        }
        F.Tube(Fist+V(-1.,-5.,4.),Fist+V(5.,-5.7,1.),2.9,2.3,White);
    };
    Arm(LeadShoulder,Off,1.);
    Arm(RearShoulder,Hand,-1.);

    if(Character)
    {
        // Keep equipment geometry shared with the whitebox. Express the actual
        // animated joint positions in the actor's side-on, unmirrored space.
        SampleCharacter(Facing,Action,T,Time,Speed,Flash,Height,Bulk);
        Points.Reset(); Colors.Reset();
        F.Height=1.; F.Roll=0.; F.Co=1.; F.Si=0.;
        auto LocalJoint=[&](const TCHAR* Joint){ V P=Grip(Joint); P.X*=F.Facing; return P; };
        Hand=Mix(LocalJoint(TEXT("hand_r")),LocalJoint(TEXT("middle_01_r")),.78)
            +(LocalJoint(TEXT("middle_02_r"))-LocalJoint(TEXT("middle_01_r"))).GetSafeNormal()*2.;
        Off=LocalJoint(TEXT("middle_01_l"));
        Head=LocalJoint(TEXT("head"))+V(5,0,9);
        RearShoulder=LocalJoint(TEXT("upperarm_r"));
    }

    if(Shield)
    {
        const V Axis=V(.72,-.65,.11).GetSafeNormal();
        const V Hub=Off+Axis*10.+(Character && !Guard?V(7.,0.,-14.):V::ZeroVector);
        const double Radius=Guard?28.:23.;
        F.Shell(Hub-Axis*6.,Hub+Axis*8.,Rubber,{{0,0,0},{.28,Radius,Radius},{.59,Radius,Radius},{.88,0,0}},16);
        F.Shell(Hub,Hub+Axis*10.,White,{{.16,Radius*.95,Radius*.95},{.49,Radius*.73,Radius*.73},{.9,0,0}},16);
        F.Tube(Hub+Axis*5.,Hub+Axis*10.,8.,7.,Team,12);
    }
    if (Gear&1)
    {
        const V O=Action==4?Off:RearShoulder+V(-9.,15.,-12.);
        const V Axis=Direction(Action==4?0.:120.);
        const V Tip=O+Axis*20.;
        F.Tube(O-Axis*27.,Tip,4.,3.,Graphite);
        for(double Side : {-1.,1.})
        {
            const V End=Tip+V(0.,12.*Side,18.*Side)-Axis*11.;
            F.Tube(Tip,End,2.9,1.,Bone);
            F.Tube(End,O-Axis*16.,.66,.66,Rubber,6);
        }
    }
    if(Gear&2)
    {
        const V Core=Off+V(9.,0.,16.+Breath);
        const double W=Action==5?10.:6.;
        F.Shell(Core-V(0,0,W*1.6),Core+V(0,0,W*1.6),Team,{{0,0,0},{.45,W,W},{1.,0,0}},6);
    }
    if(Gear&16)
    {
        F.Shell(Head,Head+V(0,0,15.),Graphite,{{0,13.,10.7},{.52,12.6,10.4,-1.},
                {.83,8.,8.,-1.},{1,0,0,-1.}},14);
        F.Tube(Head+V(1.,-10.,3.),Head+V(12.,-5.,3.),1.2,1.,Team);
    }

    V Axis=Direction(Angle);
    if(Action==3) Axis.Z*=.32;
    const V Spine=V(-Axis.Z,0.,Axis.X).GetSafeNormal();
    const double Reach=Sword?83.:44.;
    F.Tube(Hand-Axis*13.,Hand+Axis*12.,2.2,2.2,Graphite);
    F.Tube(Hand+Axis*10.-Spine*8.,Hand+Axis*10.+Spine*8.,2.,2.,Rubber);
    F.Tube(Hand-Axis*14.,Hand-Axis*11.,3.,3.,Team);
    const V Start=Hand+Axis*12.;
    const V End=Hand+Axis*Reach;
    const double W=Sword?6.:4.;
    F.Shell(Start,End,Steel,{{0,W,1.3},{.68,W,1.4},{.88,W*.61,1.1,-1.3},{1,0,0,-W*.62}},6);
    const V Edge=Start-Spine*W, Kink=Mix(Start,End,.68)-Spine*W;
    F.Tube(Edge,Kink,.87,.86,Mask,5);
    F.Tube(Kink,End+Spine*W*.62,.88,.15,Mask,5);

    if(PointCount!=Points.Num())
    {
        PointCount=Points.Num();
        Indices.Reset(PointCount*3/2);
        for(int I=0; I<PointCount; I+=4)
        {
            Indices.Add(I); Indices.Add(I+2); Indices.Add(I+1);
            Indices.Add(I); Indices.Add(I+3); Indices.Add(I+2);
        }
        Body->CreateMeshSection(0,Points,Indices,{},{},Colors,{},false);
    }
    else Body->UpdateMeshSection(0,Points,{},{},Colors,{});
}
