#include "DWStage.h"
#include "DWBlender.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace DWCauseway
{
using V = FVector;
using C = FLinearColor;

static C Tint(uint32 RGB)
{
    return C::FromSRGBColor(FColor((RGB >> 16) & 255, (RGB >> 8) & 255, RGB & 255));
}

struct FStonework
{
    TArray<V> Points;
    TArray<FColor> Colors;
    TArray<int32> Tris;
    FRandomStream Seed{192734};
    bool bSunlit = false;

    void Apply(UProceduralMeshComponent* Mesh, bool bDynamic = false)
    {
        // Project once in local space so the engraving travels with the masonry and silk.
        // The moving section keeps a fixed topology, retaining the initial bind coordinates.
        FProcMeshSection* Existing = bDynamic ? Mesh->GetProcMeshSection(0) : nullptr;
        if (!Existing || Existing->ProcVertexBuffer.Num() != Points.Num())
        {
            TArray<FVector2D> UVs;
            UVs.Reserve(Points.Num());
            for (const V& P : Points)
            {
                UVs.Emplace(P.X / 620., (P.Z + P.Y * .42) / 620.);
            }
            Mesh->CreateMeshSection(0, Points, Tris, {}, UVs, Colors, {}, false);
        }
        else Mesh->UpdateMeshSection(0, Points, {}, {}, Colors, {});
    }

    float R(float Low, float High) { return Seed.FRandRange(Low,High); }

    void Point(V Pos, C Value)
    {
        if (bSunlit)
        {
            // Irregular broad shafts cast from behind the battlements, baked into the vertices.
            const float S = float(Pos.X) + 200 + float(Pos.Y)*.31f;
            const float Veil = .5f + .5f*FMath::Cos(S*.00542f);
            const float Relief = .5f+.26f*FMath::Cos(S*.0184f)+.24f*FMath::Cos(S*.031f);
            const float Sun = Veil*Veil*(.45f+.55f*Relief);
            const float Depth = 1.f+float(Pos.Y)*.00036f;
            Value.R *= Depth*(.54f+1.08f*Sun);
            Value.G *= Depth*(.50f+.84f*Sun);
            Value.B *= Depth*(.55f+.54f*Sun);
        }
        Points.Add(Pos);
        Colors.Add(Value.ToFColor(false));
    }

    void Tri(V A, V B, V D, C CA, C CB, C CD)
    {
        int32 I = Points.Num();
        Point(A,CA); Point(B,CB); Point(D,CD);
        Tris.Add(I); Tris.Add(I+1); Tris.Add(I+2);
    }

    void Tri(V A,V B,V D,C Color) { Tri(A,B,D,Color,Color,Color); }

    void Quad(V A, V B, V D, V E, C CA, C CB, C CD, C CE)
    {
        int32 I = Points.Num();
        Point(A,CA); Point(B,CB); Point(D,CD); Point(E,CE);
        Tris.Add(I); Tris.Add(I+1); Tris.Add(I+2);
        Tris.Add(I); Tris.Add(I+2); Tris.Add(I+3);
    }

    void Quad(V A, V B, V D, V E, C Value) { Quad(A,B,D,E,Value,Value,Value,Value); }

    // View-locked linework, used for incised borders, ironwork and narrow cloth details.
    void Stroke(V A, V B, float Width, C Color, bool bFloor = false)
    {
        V Side = ((B-A) ^ (bFloor ? V::UpVector : V::RightVector)).GetSafeNormal() * (Width * .5);
        Quad(A+Side,B+Side,B-Side,A-Side,Color);
    }

    void Box(double X, double Y, double Z, double W, double Depth, double H, C Color)
    {
        V A(X-W*.5,Y-Depth*.5,Z), DX(W,0,0), DY(0,Depth,0), DZ(0,0,H);
        Quad(A,A+DX,A+DX+DZ,A+DZ,Color*.70f,Color*.82f,Color,Color*.96f);
        Quad(A+DZ,A+DZ+DX,A+DZ+DX+DY,A+DZ+DY,Color*1.47f);
        Quad(A,A+DY,A+DY+DZ,A+DZ,Color*.63f);
        A+=DX;
        Quad(A,A+DY,A+DY+DZ,A+DZ,Color*.65f);
    }

    // The short face of each flagstone is darker, the upper lip catches the sky.
    void Paver(float L, float Rgt, float F, float B, C Stone)
    {
        const float Span = Rgt-L, Mid = (L+Rgt)*.5f;
        const float Z = R(-.8f,-.05f), M = (F+B)*.5f;
        V P[] = {{L+R(0,14),F,Z},{Rgt-R(1,14),F,Z},{Rgt,F+R(3,15),Z},{Rgt,B-R(0,10),Z},
                 {Rgt-R(2,12),B,Z},{L+R(2,10),B,Z},{L,B-R(2,10),Z},{L,F+R(0,11),Z}};
        V Center(Mid,M,Z+.03);
        C Inner= Stone*R(.94f,1.13f);
        for (int32 I=0;I<8;I++)
        {
            const V A=P[I], D=P[(I+1)%8];
            const float K = (I>=3 && I<=5) ? 1.1f : .9f;
            Tri(Center,A,D,Inner,Stone*K,Stone*(K+.02f));
            if (I<2 || I==7)
            {
                V Drop(0,0,-2);
                Quad(A,D,D+Drop,A+Drop,Stone*.42f);
            }
        }
        const float Lip = R(.5f,3.1f);
        Quad(P[0],P[1],P[1]+V(-R(0,8),Lip,.05),P[0]+V(R(0,4),Lip,.05),Stone*1.3f);
        if (R(0,1)>.74f)
        {
            float X=R(L+18,Rgt-18);
            V A(X,F,Z+.16), D(X+R(-16,16),M-5,Z+.16), E(D.X+R(-18,18),B-R(2,22),Z+.16);
            Tri(A,D,D+V(2,0,0),Stone*.4f);
            Tri(D,D+V(2,0,0),E,Stone*.5f);
        }
        for(int32 I=0;I<6;I++)
        {
            V H(Mid+R(-.38f,.38f)*Span,M+R(-.34f,.34f)*(B-F),Z+.12f);
            Tri(H,H+V(R(3,19),R(-3,3),0),H+V(R(1,8),R(2,6),0),Stone*R(.57f,1.45f));
        }
    }

    void Inlay(float X, float Y, float Radius, float Width, C Color, int32 Steps = 48)
    {
        V O(X,Y,Width<3 ? .62 : .42);
        for (int32 J=0; J<Steps; ++J)
        {
            const float A = 2*UE_PI*J/Steps, D=2*UE_PI*(J+1)/Steps;
            const V S(FMath::Cos(A), FMath::Sin(A),0), T(FMath::Cos(D), FMath::Sin(D),0);
            Quad(O+S*Radius,O+T*Radius,O+T*(Radius-Width),O+S*(Radius-Width),Color);
        }
    }

    void Seal(float X, float Y)
    {
        const C S=Tint(0x574a45), G=Tint(0xaa8560);
        Inlay(X,Y,142,8,S);
        Inlay(X,Y,139,2,G);
        Inlay(X,Y,115,2,S);
        Inlay(X,Y,74,5,S,4);
        Inlay(X,Y,60,3,G,4);
        Inlay(X,Y,35,4,S);
        Inlay(X,Y,13,10,G,12);
        for(int32 J=0;J<24;++J)
        {
            const float A = 2*UE_PI*J/24;
            V From(X,Y,.7), Dir(FMath::Cos(A),FMath::Sin(A),0), Side(-Dir.Y,Dir.X,0);
            Tri(From+Dir*132+Side*4,From+Dir*132-Side*4,From+Dir*(J%3 ? 120 : 86),S);
        }
    }

    void Deck()
    {
        bSunlit = true;
        for (int32 Lane=-1; Lane<=1; ++Lane)
        {
            const float Y = Lane*430.f;
            Box(0,Y,-34,9420,430,28,Tint(0x433938));
            // Uneven broad courses; pale ash accumulates along the far edges.
            constexpr float Edges[] = {-193,-132,-42,42,132,193};
            for(int32 Row=0; Row<5; ++Row)
            {
                const C Base = Tint(Row==0 ? 0x776764 : Row==4 ? 0x917f73 : 0x9b8980)
                     * (Lane>0 ? 1.06f : Lane<0 ? .84f : 1.0f);
                float X=-4710;
                while(X<4710)
                {
                    float W=R(99,218);
                    Paver(X+1,X+W-1,Y+Edges[Row]+1,Y+Edges[Row+1]-1,Base*R(.82f,1.14f));
                    X+=W;
                }
            }
            for (int32 K=-4; K<=4; K++)
            {
                // A different arrangement in each road makes side-scrolling progress legible.
                if (K%3==Lane || (K%3==-2 && Lane==1) || (K%3==2 && Lane==-1)) Seal(K*1160-200,Y);
            }
            for(int32 Sign : {-1,1})
            {
                const float Edge=Y+Sign*192;
                Box(0,Edge,-3,9420,6,3.18,Tint(0x58423a));
                Box(0,Edge-Sign*6,-3,9420,2,3.2,Tint(0x866345));
                for(int32 I=-30; I<30; I++)
                {
                    float X=157*I+78;
                    Box(X,Edge+Sign*11,-6,154,16,6,Tint(0x594b47)*R(.77f,1.12f));
                    Box(X,Edge+Sign*18,-3,153,3,3.14,Tint(0x967153));
                }
            }
            if(Lane<1)
            {
                Box(0,Y+215,-2,9420,16,1.9,Tint(0x251e25));
                for (int32 I=-20; I<20; ++I)
                {
                    float X=I*237+24;
                    V O(X,Y+215,.8);
                    Quad(O-V(49,0,0),O+V(0,29,0),O+V(49,0,0),O-V(0,29,0),Tint(0x493a34));
                    Quad(O-V(31,0,-.1),O+V(0,20,.1),O+V(31,0,.1),O-V(0,20,-.1),Tint(0x9e7440));
                    Quad(O-V(20,0,-.2),O+V(0,13,.2),O+V(20,0,.2),O-V(0,13,-.2),Tint(0x493a34));
                }
            }
        }
        bSunlit = false;
    }

    void Chain(V From, V To, float Sag, int32 Count, C Color)
    {
        V A=From;
        for (int32 I=1; I<=Count; I++)
        {
            const float T=float(I)/Count;
            V B=From+(To-From)*T-V(0,0,4*Sag*T*(1-T));
            Stroke(A,B,3.5,Color);
            Stroke(A+(B-A)*.12,B-(B-A)*.12,6,Color);
            Stroke(A+V(0,-1,1.8),B+V(0,-1,1.8),1,Color*2.f);
            A=B;
        }
    }

    void Spear(V O, float H, float W, C Color)
    {
        const V Peak = O+V(0,0,H);
        Tri(O-V(W,0,0),O+V(0,-W,0),Peak,Color*.75f);
        Tri(O+V(0,-W,0),O+V(W,0,0),Peak,Color*1.3f);
        Tri(O+V(W*.78,0,0),O+V(W,0,0),Peak,Color*2.3f);
    }

    void Rubble(float X,float Y,float Z,float W,float H,C Color)
    {
        V A(X-W*.5,Y,Z), B(X-W*R(.08f,.39f),Y+W*.3,Z+H*R(.5f,1.f)), D(X+W*R(.12f,.47f),Y+W*.23,Z+H*R(.66f,1.f)),
            E(X+W*.5,Y,Z), F(X+W*.13,Y-W*.29,Z+H*.54), G(X-W*.04,Y-W*.33,Z);
        Tri(A,B,F,Color*.89f);
        Tri(B,D,F,Color*1.57f);
        Tri(F,D,E,Color*1.25f);
        Tri(E,G,F,Color*.71f);
        Tri(A,F,G,Color*.66f);
    }

    void Bridge(TArray<V>& Fires)
    {
        const C Iron=Tint(0x251d21), Dark=Tint(0x342829), Rail=Tint(0x53413d), Gold=Tint(0xc08f53);
        Box(0,-632,-680,9420,26,666,Iron);
        for(int32 K=-18;K<18;K++)
        {
            const float X=K*266;
            for(int32 J=0;J<4;J++)
            {
                const float H=R(10,18);
                Box(X+J*66.5,-640,-H-4,64,19,H,Dark*R(.9f,1.27f));
            }
            Box(X+100,-647,-26,264,14,6,Rail);
            Box(X+100,-647,-32,264,10,4,Iron);
            Box(X,-659,-481,34,36,445,Dark);
            Box(X,-662,-41,58,41,19,Rail);
            Box(X,-667,-22,65,46,9,Dark);
            for(int32 Side : {-1,1})
            {
                V A(X+Side*14,-663,-176);
                for(int32 J=1;J<=9;J++)
                {
                    const float T=J/9.f;
                    V B(X+Side*(14+119*T*T),-663,-176+137*T);
                    Stroke(A,B,19,Dark);
                    Stroke(A+V(0,-1,4),B+V(0,-1,4),3,Rail);
                    A=B;
                }
            }
            Chain(V(X,-691,-22),V(X+266,-691,-22),57,19,Iron*.68f);
            if(K%2==0)
            {
                V O(X,-706,-45);
                for(int32 J=-3;J<=3;J++)
                {
                    const V A(X+J*7-3.5,-703,-29), B=A+V(7,0,0);
                    const V F(-7,0,-R(38,92)+5*FMath::Abs(J));
                    C Velvet=Tint(0x702629)*R(.61f,1.f);
                    Quad(A,B,B+F,A+F,Velvet,Velvet,Velvet*.45f,Velvet*.34f);
                    Tri(A+F,B+F,A+F+V(-2,0,-17),Velvet*.41f);
                }
                Quad(O-V(12,0,0),O+V(0,0,19),O+V(12,0,0),O-V(0,0,19),Tint(0x79513a));
                Tri(O-V(4,1,0),O+V(4,-1,0),O+V(0,-1,13),Gold);
            }
        }

        // Broken back parapet and the alternating cressets.
        for(int32 K=-13; K<=13; K++)
        {
            float X=378*K-26;
            Box(X,688,-48,376,70,51,Dark);
            for(int32 J=0;J<7;J++)
            {
                const float Pos=X-162+J*54, H=R(10,42);
                Box(Pos,703,0,52,58,H,Rail*R(.78f,1.15f));
                Box(Pos,703,H,53,60,3,Rail*R(1.f,1.53f));
                for (int32 Pit=0;Pit<3;Pit++)
                {
                    const V Cut(Pos+R(-20,20),673,H*R(.36f,.98f));
                    Tri(Cut,Cut+V(R(3,11),0,R(0,2)),Cut+V(-2,0,R(-3,0)),Rail*R(.42f,1.35f));
                }
                for(int32 L=0;L<4;L++) Rubble(Pos+R(-23,23),R(635,667),0,R(6,34),R(3,14),Rail);
            }
            if(K%3==2 || K%3==-1) continue;
            Box(X,669,-6,58,60,15,Dark);
            Box(X,669,9,42,46,46,Iron);
            Box(X,669,49,48,52,9,Rail);
            Box(X,669,58,32,36,15,Dark);
            Box(X,669,70,59,56,5,Tint(0x904a2f));
            for(int32 Side : {-1,1})
            {
                const V Lean(10*Side,0,-18);
                V Rung(X+Side*29,637,73);
                Stroke(Rung,Rung+Lean*.94,5,Tint(0x633d2c));
                Box(X+Side*17,645,9,3,5,38,Tint(0x50302a));
            }
            Box(X,669,75,67,64,5,Dark);
            Box(X,669,80,65,62,2.6,Tint(0xf68b38));
            for (int32 J=-2; J<=2;J++) Spear(V(X+J*14,636,77),J%2 ? 13 : 23,3,Iron);
            Fires.Add(V(X,665,82));
            // Broken torchlight reflected in the pitted back course.
            for(int32 J=0; J<46; J++)
            {
                float D=R(0,1);
                V O(X+R(-43,43)*(1+D*.6),614-D*104,.62);
                C Gleam=Tint(J%5==0 ? 0xffbb60 : 0xd68640)*R(.57f,1.1f)*(1-.63f*D);
                Tri(O-V(R(1,10),0,0),O+V(R(4,17),1,0),O+V(2,R(2,8),0),Gleam);
            }
            for(int32 J=0; J<3; J++)
            {
                const float Px=X+R(-100,100);
                Box(Px,643,0,4,4,R(10,18),Tint(0xa8805c));
                Spear(V(Px,643,17),9,2.2f,Tint(0xffcc68));
            }
        }
    }

    void Arch(V Spring, int32 Sign, float Reach, float Lift, float Thickness, int32 Blocks, C Color)
    {
        auto Position = [=](float T,float Offset)
        {
            // Tangent changes from vertical at the springer to an oblique shoulder at the crown.
            return Spring + V(Sign*(T*T*Reach + Offset),0,Lift*(1.42*T-.42*T*T)-Offset*T*.8);
        };
        const V Depth(0,61,0), Facing(0,-1,0);
        for(int32 J=0;J<Blocks;J++)
        {
            const float T0 = J/14.f, T1=(J+.99f)/14.f;
            const V A=Position(T0,0), B=Position(T0,Thickness), D=Position(T1,Thickness), E=Position(T1,0);
            const C Block=Color*R(.87f,1.12f);
            Quad(A,B,D,E,Block);
            Quad(B,D,D+Depth,B+Depth,Block*.68f);
            Quad(A,E,E+Depth,A+Depth,Block*1.62f);
            Stroke(A+Facing,E+Facing,5,Block*1.7f);
            Stroke(B+Facing,D+Facing,8,Block*.78f);
            Stroke(B+Facing,D+Facing,2,Block*2.1f);
            if (J==Blocks-1)
            {
                Quad(E,D,D+Depth,E+Depth,Block*1.86f);
                Rubble(E.X+Sign*Thickness*.42,E.Y+23,E.Z-11,Thickness*.8,R(17,39),Color);
            }
            if(J%2==1)
            {
                V P=(E+A)*.5;
                Spear(P,R(21,53),6,Color);
            }
        }
    }

    void Spire(V O, float W, float H, C Stone)
    {
        Box(O.X,O.Y,O.Z,W,W,H,Stone);
        Box(O.X,O.Y,O.Z+H-16,W*1.22,W*1.22,7,Stone*1.18f);
        Box(O.X,O.Y,O.Z+H,W*1.3,W*1.3,5,Stone*.88f);
        Spear(O+V(0,0,H+5),W*2.8f,W*.52f,Stone*.89f);
        for(int32 J : {-1,1})
        {
            Box(O.X+J*W*.4,O.Y-W*.5,O.Z,W*.14,9,H-12,Stone*.79f);
            Spear(O+V(J*W*.49,-W*.48,H),W*1.41f,W*.14f,Stone*1.17f);
        }
    }

    void Cathedral(TArray<V>& Flags)
    {
        const C Mist=Tint(0x856451), Stone=Tint(0x382e2d), Ash=Tint(0x533f38), Warm=Tint(0xaa7853);
        for(int32 K=-5; K<=5; ++K)
        {
            const float X=-200.f+K*1130.f;
            // The back edge crumbles away beneath the mountain haze.
            for (int32 J=0; J<24; ++J)
            {
                const float Px=X-552+47*J;
                Rubble(Px,1060,-158,R(81,190),R(69,141),Mist);
                Rubble(Px-20,935,-136,R(70,162),R(66,146),Ash);
                if (J%6==0 && K!=0) Spire(V(Px,1140,-165),R(21,43),R(97,248),Mist);
            }
        }
        for (int32 K=-4; K<=4; K++)
        {
            const float X=-200+K*1330+665;
            const float H=K==0 ? 205.f : K==-1 ? 166.f : R(89,233);
            Spire(V(X-89,964,-126),38,H+157,Mist);
            Spire(V(X+96,935,-112),48,H+72,Mist);
            Spire(V(X+145,1006,-152),25,H+58,Mist);
            V Spring(X,829,H);
            for (int32 Sign : {-1,1})
            {
                const int32 Count=(K==0 && Sign==-1) ? 5 : (K==-1 && Sign==1) ? 7 : Seed.RandRange(6,14);
                Arch(Spring+V(32*Sign,0,0),Sign,633,315,38,Count,Stone);
                Spire(V(X+Sign*53,850,-138),32,H+178,Ash);
                Box(X+Sign*69,846,-117,10,36,H+126,Stone);
                Spear(V(X+Sign*69,846,H+9),47,7,Warm);
            }
            for(int32 J=0;J<15;J++)
            {
                const float Z=H-(J+1)*32;
                Box(X,842,Z,86,90,31.8,Stone*R(.88f,1.23f));
                Box(X-39,792,Z,6,15,31.8,Warm*R(.32f,.79f));
                Box(X+39,792,Z,6,15,31.8,Stone*.8f);
                for(int32 Pit=0;Pit<6;Pit++)
                {
                    V V0(X+R(-32,31),794,Z+R(0,27));
                    Tri(V0,V0+V(R(1,10),0,2),V0+V(-2,0,R(3,12)),Stone*R(.55f,2.f));
                }
            }
            Spire(Spring+V(0,15,0),61,66,Stone);
            Box(X,843,H-21,122,121,14,Ash);
            Box(X,843,H-7,143,128,7,Stone);
            if(K%3!=1)
            {
                Box(X,761,H-53,120,7,6,Tint(0x473339));
                Box(X,759,H-49,117,8,2,Tint(0x977453));
                Flags.Add(V(X,759,H-53));
            }
            // Broken iron fixture hanging from one shoulder of a ruined arch.
            const int32 Side=K%2==0 ? 1 : -1;
            V Anchor=Spring+V(Side*118,847,113);
            Chain(Spring+V(0,-9,-69),Anchor,65,17,Stone*.73f);
            if(K%3==0)
            {
                const V Pendant=Anchor-V(0,0,R(93,156));
                Chain(Anchor,Pendant,0,14,Stone*.69f);
                Box(Pendant.X,Pendant.Y,Pendant.Z-14,16,16,14,Tint(0xb75b31));
                Box(Pendant.X,Pendant.Y,Pendant.Z-17,19,19,4,Stone);
                Spear(Pendant,14,14,Stone);
            }
        }
    }

    void Flame(V O, float Time)
    {
        const float A=Time*6+O.X*.025;
        for(int32 J=-3;J<=3;J++)
        {
            const float Wind=FMath::Sin(A+J*3.3)*7;
            const float H=(54.f-8.f*FMath::Abs(J))*(.76f+.2f*FMath::Sin(A*1.65+J*2.41));
            const float W=R(4.f,10.f);
            V L=O+V(J*7,2*J,-1), P=L+V(-5+Wind*.35,0,H*.47), Tip=L+V(-10+Wind,0,H);
            C Cinder=Tint(0xff9a31), Blush=Tint(0xfd521c), Core=Tint(0xffe989);
            Quad(L-V(W,0,0),L+V(W,0,0),P+V(W*.6,0,0),P-V(W*.6,0,0),Core,Core,Cinder,Cinder);
            Tri(P-V(W*.6,0,0),P+V(W*.6,0,0),Tip,Cinder,Cinder,Blush);
            const float T=FMath::Frac(Time*R(.52f,1.23f)+R(0,1));
            const V S=L+V(-T*43+Wind,0,T*R(49,114));
            Tri(S,S+V(2,0,1),S+V(-.8,0,4),FMath::Lerp(Core,Blush,T));
        }
        Tri(O-V(18,10,0),O+V(19,-10,0),O+V(-8,-11,23+FMath::Sin(A)*8),Tint(0xffee9a));
    }

    void Banner(V O,float Time)
    {
        // Strips terminate at different lengths. The fabric travels toward the prevailing wind.
        auto Cloth=[&](int32 I,float T)
        {
            const float S=Time*2.15f+O.X*.012f-T*7.f+I*.49f;
            return O+V((I-5)*8 - T*(17+FMath::Cos(S)*5),T*11*FMath::Sin(S),-T*191);
        };
        const C Thread=Tint(0xba8450), Maroon=Tint(0x76262b);
        for(int32 I=0;I<10;I++)
        {
            const float End=.86f-FMath::Abs(5-I)*.04f+R(-.12f,.13f);
            for(int32 J=0;J<8; J++)
            {
                const float A=J*.08f, B=J==7 ? End : (J+1)*.08f;
                C Fold=(I==1 || I==8 ? Maroon*1.5f : Maroon)*(.83f+.24f*FMath::Sin(I*1.67f+Time*2-J*.5));
                Quad(Cloth(I,A),Cloth(I+1,A),Cloth(I+1,B),Cloth(I,B),Fold);
            }
            Tri(Cloth(I,End),Cloth(I+1,End),Cloth(I,End+R(.03f,.21f)),Maroon*.76f);
        }
        V A=Cloth(5,.1f)-V(0,16,0), B=Cloth(3,.24f)-V(0,16,0), D=Cloth(7,.24f)-V(0,16,0), E=Cloth(5,.39f)-V(0,16,0);
        Stroke(A,B,2,Thread);
        Stroke(A,D,2,Thread);
        Stroke(B,E,2,Thread);
        Stroke(D,E,2,Thread);
        Stroke(Cloth(5,.2f)-V(0,17,0),Cloth(5,.51f)-V(0,17,0),2,Thread);
    }
};
}

ADWStage::ADWStage()
{
    PrimaryActorTick.bCanEverTick=false;
    Causeway=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Ash bridge"));
    SetRootComponent(Causeway);
    Ruins=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Broken triforium"));
    Ruins->SetupAttachment(Causeway);
    Embers=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Cressets and pennons"));
    Embers->SetupAttachment(Causeway);
    for(UProceduralMeshComponent* Part : {Causeway.Get(),Ruins.Get(),Embers.Get()})
    {
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(false);
    }
}

void ADWStage::Setup(UMaterialInterface* Material)
{
    using namespace DWCauseway;
    Standards.Reset();
    Braziers.Reset();
    Causeway->SetMaterial(0,Material);
    Ruins->SetMaterial(0,Material);
    Embers->SetMaterial(0,Material);
    FStonework Stage, Skyline;
    Stage.Deck();
    Stage.Bridge(Braziers);
    Stage.Apply(Causeway);
    DWAttachBlender(this,Material,0);
    Skyline.Cathedral(Standards);
    Skyline.Apply(Ruins);
    Animate(-200,0);
}

void ADWStage::Animate(float CameraX,float Time)
{
    using namespace DWCauseway;
    const V Drift((CameraX+200.f)*.37f,0,0);
    Ruins->SetRelativeLocation(Drift);
    FStonework Effects;
    for(V P : Braziers) Effects.Flame(P,Time);
    for(V P : Standards) Effects.Banner(P+Drift,Time);

    // Shallow parallax. Dust wraps outside the edges of the view, never through the collision plane.
    for(int32 I=0;I<167;I++)
    {
        const float Distance=Effects.R(0,1);
        const float X=Effects.R(0,2300)-Time*(32+Distance*74)-CameraX*(.24f+Distance*.71f);
        const float Z=Effects.R(0,1280)-Time*Effects.R(11,51);
        const float W=.55f+Distance*Distance*1.94f;
        V P(CameraX+X-FMath::FloorToFloat(X/2300)*2300-1150,Distance>.73f ? -811 : 802,
            Z-FMath::FloorToFloat(Z/1280)*1280+FMath::Cos(Time*1.4f+I)*12-177);
        const C Color=Tint(I%7==0 ? 0xe98a45 : (I%3 ? 0xc6ad94 : 0x645457));
        Effects.Tri(P,P+V(W*1.64,0,W*1.4),P+V(-W*.6,0,W*.95),Color);
    }
    Effects.Apply(Embers,true);
}

