    void West()
    {
        // World X increases to screen left. Keep the exterior horizon level through both regions.
        const C Haze=Paint(0xc9c9c9), Chalk=Paint(0xb7b7b7), Ash=Paint(0x989898);
        const C Rock=Paint(0x858585), Iron=Paint(0x707070), Recess=Paint(0x626262);
        const C Indigo=Paint(0x798398), Verdigris=Paint(0x72958f);

        this->Face(6000,14600,1710,-800,740,Ash,Paint(0xefefef));

        // XZ strips with a true perpendicular width, shared by the swords and lock machinery.
        auto Beam=[&](double X0,double Z0,double X1,double Z1,double Y,double W,C Tint)
        {
            const V A(X0,Y,Z0), B(X1,Y,Z1);
            const V N=V(Z0-Z1,0.,X1-X0).GetSafeNormal()*(W*.5);
            this->Quad(A-N,B-N,B+N,A+N,Tint*.87f,Tint*.87f,Tint,Tint);
        };

        // One angular shelf, split along the ridge. The toe descends past the cutaway.
        auto Crag=[&](double X0,double X1,double Y,double Top,double Lean,C Tint)
        {
            const double W=X1-X0;
            const V A(X0,Y,-310), B(X1,Y,-310);
            const V Crest(X0+W*(.48+Lean),Y,Top);
            const V L(X0+W*(.26+Lean),Y,Top-27);
            const V R(X0+W*(.72+Lean),Y,Top-13);
            const V Foot(X0+W*.48,Y,-310);
            const V Edge=FMath::Lerp(Crest,L,.19);
            const V Split=FMath::Lerp(A,Foot,.81);
            this->Quad(A,Split,Edge,L,Tint*.61f,Tint*.73f,Tint,Tint*.91f);
            this->Quad(Foot,B,R,Crest,Tint*.53f,Tint*.49f,Tint*.74f,Tint*.69f);
            const V Depth(0,45,0);
            this->Quad(L,Crest,Crest+Depth,L+Depth,Tint*1.2f);
            this->Quad(Crest,R,R+Depth,Crest+Depth,Tint*1.07f);
            this->Quad(Split,Foot,Crest,Edge,Tint*.78f,Tint*.84f,Tint*1.13f,Tint);
        };

        // The far shore breaks up behind the lock. Leave strips of clear sky above the saddles.
        for(int32 I=0;I<10;++I)
        {
            const double X=6000.+I*860.;
            const double H=I<5 ? 30.+(I*53)%65 : -7.+(I*37)%48;
            Crag(X,X+522,1260,H,-.14,Chalk);
            Crag(X+375,X+860,1210,H-29,.08,Haze);
        }
        this->Face(6000,14600,1140,-470,-48,Iron,Ash);
        this->Face(6000,14600,1139,-51,-48,Chalk,Chalk);

        // Widow's Teeth. The sword axis runs from the buried point to the quillons.
        auto Sword=[&](double X0,double Z0,double X1,double Z1,double Y,double Scale,bool Flag)
        {
            const V Base(X0,Y,Z0), Grip(X1,Y,Z1);
            const V Axis=(Grip-Base).GetSafeNormal()*Scale;
            const V Side(Axis.Z,0.,-Axis.X);
            auto Hilt=[&](double U,double H){return Grip+Side*U+Axis*H;};
            auto Band=[&](double U0,double U1,double H0,double H1,C Tint)
            {
                this->Quad(Hilt(U0,H0),Hilt(U1,H0),Hilt(U1,H1),Hilt(U0,H1),Tint*.83f,Tint*.83f,Tint,Tint);
            };
            const V PointL=Base-Side*5., PointR=Base+Side*5.;
            this->Quad(PointL,Base,Grip,Hilt(-23,0),Iron,Ash,Chalk,Ash);
            const V Bevel=FMath::Lerp(Base,PointR,.69);
            this->Quad(Base,Bevel,Hilt(19,0),Grip,Iron,Iron,Rock,Rock);
            this->Quad(Bevel,PointR,Hilt(23,0),Hilt(19,0),Ash,Ash,Chalk,Chalk);
            Band(-25,25,0,16,Iron);
            for(int32 S : {-1,1})
            {
                const double U=S*25.;
                const double Tip=S*84.;
                const V RootL=Hilt(U,0), RootH=Hilt(U,16);
                const V TipL=Hilt(Tip,-18), TipH=Hilt(Tip+S*5.,-10);
                if(S>0) this->Quad(RootL,TipL,TipH,RootH,Iron);
                else this->Quad(TipL,RootL,RootH,TipH,Iron);
            }
            Band(-9,9,16,17,Recess);
            Band(-9,9,23,59,Recess);
            Band(-9,9,67,68,Recess);
            Band(-11,11,17,23,Indigo);
            Band(-11,11,59,67,Indigo);
            Band(-15,15,68,81,Ash);
            Band(-9,9,81,87,Iron);
            if(Flag)
            {
                // A single torn pennant streams toward decreasing X, away from the exit.
                const V P=Hilt(0,51)+V(0,-4,0);
                this->Quad(P+V(-61,0,-30),P+V(0,0,-14),P,P+V(-61,0,-9),Indigo);
                this->Quad(P+V(-145,0,-28),P+V(-61,0,-30),P+V(-61,0,-9),P+V(-133,0,-13),Indigo*.82f);
            }
        };

        // Broken cliff lip, the first leaning sword and a low saddle toward the sea stacks.
        Crag(6000,6400,980,116,.14,Rock);
        Crag(6120,6340,905,173,.18,Ash);
        Crag(6280,6600,864,77,.12,Rock);
        Sword(6390,-106,6680,114,814,.83,true);
        Crag(6340,6760,763,38,-.09,Ash);
        Crag(6730,6970,1020,101,-.15,Ash);
        Crag(6820,7060,934,146,-.19,Rock);
        Crag(6880,7140,869,74,-.19,Iron);

        // A field of narrow teeth frames the upright hilt at the region center.
        Crag(7110,7320,971,65,.21,Rock);
        Crag(7260,7430,888,139,.2,Ash);
        Crag(7350,7550,823,105,.19,Rock);
        Crag(7510,7650,913,52,.23,Ash);
        Sword(7670,-61,7470,98,784,.68,false);
        Crag(7450,7810,732,32,.16,Rock);
        Crag(7700,8190,1027,83,.13,Ash);
        Crag(7860,8120,907,128,-.13,Rock);
        Sword(7950,-147,8020,134,773,1.08,true);
        Crag(7770,8300,711,49,-.03,Ash);
        Crag(8150,8380,894,114,.12,Rock);
        Crag(8280,8430,809,155,.1,Ash);
        Crag(8370,8550,756,71,.21,Rock);

        // Fallen blade bridges the notch between two slabs. A second blade juts from the far bank.
        Crag(8510,8740,964,54,.09,Rock);
        Crag(8710,8870,985,100,.13,Ash);
        Crag(8870,9160,1025,35,-.13,Rock);
        Sword(8600,18,9070,94,818,1.03,false);
        Crag(8540,8720,742,61,.04,Ash);
        Crag(9010,9240,738,53,.14,Rock);
        Crag(9160,9500,971,151,-.19,Rock);
        Crag(9270,9560,887,93,-.16,Ash);
        Sword(9370,-80,9595,111,801,.89,true);
        Crag(9310,9680,726,45,-.2,Rock);
        Crag(9610,9840,937,90,-.14,Ash);
        Crag(9760,10000,849,48,-.12,Rock);

        // Drowned Lock. Low water in front of the quay, higher upstream behind the vanes.
        this->Face(10000,14600,1050,-430,-26,Iron,Verdigris);
        this->Face(10000,14600,1049,-29,-26,Verdigris*1.27f,Verdigris*1.27f);
        this->Face(10000,14600,690,-420,-57,Recess,Verdigris*.95f);
        this->Face(10000,14600,689,-60,-57,Verdigris*1.21f,Verdigris*1.21f);

        auto Pier=[&](double X,double Y,double W,double H)
        {
            this->Block(X,Y,-320,W,86,H+310,Rock);
            this->Block(X,Y-6,H-10,W+14,99,10,Ash);
            this->Block(X,Y-4,-31,W+7,94,18,Iron);
            this->Face(X-W*.5,X-W*.35,Y-1,-13,H-10,Iron,Ash);
        };
        auto Quay=[&](double X0,double X1,double H)
        {
            this->Block((X0+X1)*.5,970,-315,X1-X0,65,309+H,Rock);
            this->Block((X0+X1)*.5,958,H-6,X1-X0,84,6,Chalk);
        };
        auto Ring=[&](double X,double Z,double Y,double R,double Thickness,C Tint)
        {
            auto Rim=[&](double Angle,double Radius)
            {
                return V(X+FMath::Cos(Angle)*Radius,Y,Z+FMath::Sin(Angle)*Radius);
            };
            for(int32 I=0;I<24;++I)
            {
                const double A=UE_DOUBLE_PI*I/12., B=UE_DOUBLE_PI*(I+1)/12.;
                const V A0=Rim(A,R), B0=Rim(B,R);
                const V Depth(0,15,0);
                this->Quad(Rim(A,R-Thickness),A0,B0,Rim(B,R-Thickness),Tint*.8f,Tint,Tint,Tint*.8f);
                this->Quad(A0,A0+Depth,B0+Depth,B0,Tint*1.13f);
            }
        };
        auto Wheel=[&](double X,double Z,double R,double Y)
        {
            Pier(X,Y+102,48,Z+23);
            for(int32 I=0;I<12;++I)
            {
                const double Angle=UE_DOUBLE_PI*I/6.;
                const double DX=FMath::Cos(Angle), DZ=FMath::Sin(Angle);
                if(I%2==0)
                {
                    Beam(X+DX*10,Z+DZ*10,X+DX*R,Z+DZ*R,Y+6,11,Iron);
                }
                Beam(X+DX*(R-7),Z+DZ*(R-7),X+DX*(R+11),Z+DZ*(R+11),Y-2,21,Rock);
            }
            Ring(X,Z,Y,R,13,Iron);
            Ring(X,Z,Y-3,R-11,4,Ash);
            this->Block(X,Y-7,Z-16,32,31,32,Iron);
            this->Block(X,Y-11,Z-9,18,6,18,Verdigris);
        };
        auto Hoist=[&](double X,double H,int32 Dir)
        {
            // Cantilever, hanging balance weight and operator-side windlass.
            Pier(X,865,70,62);
            this->Block(X,832,62,25,46,H-62,Iron);
            Beam(X,H-88,X+Dir*111.,H-10,823,15,Rock);
            this->Block(X+Dir*55.,811,H-10,208,53,14,Iron);
            this->Block(X-Dir*34.,800,H-52,32,52,42,Rock);
            const double End=X+Dir*143.;
            Ring(End,H-4,803,14,7,Ash);
            this->Block(End,815,H-107,5,7,97,Iron);
            this->Block(End,792,H-135,37,47,30,Verdigris);
            Ring(X,87,807,24,8,Rock);
            Beam(X-17,70,X+17,104,801,7,Ash);
        };

        // Intake stairs and an unloading crane; paired overshot wheels below the feeder trough.
        Quay(10000,10200,29);
        Quay(10200,10400,54);
        Quay(10400,10620,79);
        Pier(10048,873,73,62);
        Pier(10207,842,58,94);
        Hoist(10427,184,1);
        Quay(10620,11380,39);
        Pier(10678,899,77,164);
        Pier(11004,867,69,162);
        Pier(11312,882,81,132);
        this->Block(10841,841,143,389,78,17,Ash);
        this->Block(11161,834,112,353,72,16,Ash);
        this->Face(10780,10832,828,-41,143,Verdigris*.76f,Verdigris*1.09f);
        this->Face(11100,11133,820,-41,112,Verdigris*.76f,Verdigris*1.09f);
        Wheel(10844,65,105,760);
        Wheel(11169,42,82,749);

        // Staggered stop boards. Leave the central basin open between the two crane silhouettes.
        Quay(11380,11760,69);
        for(int32 I=0;I<3;++I)
        {
            const double X=11452.+I*116.;
            Pier(X,810,41,122-I*18.);
            if(I<2)
            {
                this->Block(X+58,849,-250,82,31,325-I*22.,Iron);
                Beam(X+17,7,X+99,70-I*22.,838,11,Ash);
            }
        }
        Hoist(11876,204,-1);
        Quay(11760,12340,17);
        Pier(12012,820,50,52);
        Pier(12246,845,54,81);
        Hoist(12338,161,1);

        // Last wheel and baffled spillway give way to the tall extraction gate.
        Quay(12340,12984,53);
        Wheel(12594,71,116,751);
        Pier(12755,865,52,124);
        Pier(12915,820,71,144);
        this->Block(12835,841,108,204,64,15,Ash);
        for(int32 I=0;I<3;++I)
        {
            const double X=12798.+I*36.;
            this->Face(X-13,X+13,829,-63,108,Verdigris*.81f,Verdigris*1.2f);
        }

        // X=13300 is the only tall open passage. Two recessed mitre leaves point toward its center.
        const double ExitX=13300.;
        this->Face(ExitX-177,ExitX+177,942,-310,152,Iron,Recess);
        for(int32 S : {-1,1})
        {
            const double X=ExitX+S*191.;
            const double LeafX=ExitX+S*106.;
            Quay(X-125,X+125,76);
            this->Block(LeafX,883,-302,105,34,441,Rock);
            for(double H : {10.,122.}) this->Block(LeafX,866,H,106,24,11,Iron);
            Beam(ExitX+S*154.,128,ExitX+S*60.,15,865,13,Iron);
            Pier(X,770,85,206);
            this->Block(X,764,206,59,92,20,Ash);
            this->Block(X,751,79,46,24,93,Verdigris);
            this->Block(X,748,147,46,12,6,Chalk);
            this->Block(ExitX+S*145.,755,-294,15,71,444,Iron);
            this->Block(ExitX+S*49.,864,-302,9,42,439,Verdigris);
            Ring(X,191,753,19,9,Iron);
            Pier(ExitX+S*272.,831,51,107);
        }
        this->Block(ExitX,779,151,303,96,20,Ash);
        this->Block(ExitX,767,143,311,82,8,Iron);
        for(int32 I=-5;I<=5;++I) this->Block(ExitX+24.*I,811,121,9,18,22,Iron);
        this->Block(ExitX,752,134,59,37,48,Verdigris);
        Beam(ExitX-19,162,ExitX,147,744,7,Chalk);
        Beam(ExitX,147,ExitX+19,162,743,7,Chalk);

        // Beyond extraction the canal closes against a stepped abutment at the camera limit.
        Quay(13616,13920,61);
        Hoist(13816,179,-1);
        Quay(13920,14270,99);
        Quay(14270,14600,137);
        for(int32 I=0;I<4;++I)
        {
            const double X=13960.+I*168.;
            Pier(X,854,81,116.+I*24.);
            if(I<3) Beam(X+39,47,X+129,106.+I*24.,876,15,Iron);
        }
    }
