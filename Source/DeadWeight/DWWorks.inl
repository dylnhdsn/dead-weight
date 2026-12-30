    void Works()
    {
        const C Soot=Paint(0x505050), Recess=Paint(0x686868), Iron=Paint(0x818181);
        const C Ash=Paint(0x969696), Edge=Paint(0xacacac), Lime=Paint(0xbcbcbc);
        const C Ember=Paint(0xb3886d), Patina=Paint(0x769693);

        // Beams have a front face and a narrow return along their upper edge.
        auto Strut=[&](double X0,double Z0,double X1,double Z1,double Y,double W,C Shade)
        {
            const double DX=X1-X0,DZ=Z1-Z0;
            const double K=.5*W/FMath::Sqrt(DX*DX+DZ*DZ);
            const V Start(X0,Y,Z0),Finish(X1,Y,Z1),N(-DZ*K,0,DX*K);
            Quad(Start-N,Finish-N,Finish+N,Start+N,Shade*.87f,Shade*.87f,Shade,Shade);
            const V Return(0,W*.7,0);
            const V Top=DX>=0?N:N*(-1.);
            if(DX>=0)
                Quad(Start+Top,Finish+Top,Finish+Top+Return,Start+Top+Return,Shade*1.15f);
            else
                Quad(Finish+Top,Start+Top,Start+Top+Return,Finish+Top+Return,Shade*1.15f);
        };
        auto Hoop=[&](double X,double Y,double Z,double RX,double RZ,double W,int32 Steps,C Shade)
        {
            auto Rim=[&](int32 J,double Inset)
            {
                const double T=J*2.*UE_DOUBLE_PI/Steps;
                return V(X+(RX-Inset)*FMath::Cos(T),Y,Z+(RZ-Inset)*FMath::Sin(T));
            };
            for(int32 J=0;J<Steps;++J)
            {
                const C Tone=J<Steps/2?Shade:Shade*.8f;
                Quad(Rim(J,0),Rim(J+1,0),Rim(J+1,W),Rim(J,W),Tone);
            }
        };
        auto Drum=[&](double X,double Y,double Z,double R,C Hub)
        {
            Hoop(X,Y,Z,R,R,R*.17,24,Edge);
            Hoop(X,Y-1,Z,R*.88,R*.88,R*.055,24,Iron);
            for(int32 J=0;J<4;++J)
            {
                const double T=(J+.5)*UE_DOUBLE_PI/4.;
                const double DX=.87*R*FMath::Cos(T),DZ=.87*R*FMath::Sin(T);
                Strut(X-DX,Z-DZ,X+DX,Z+DZ,Y+2+J,R*.11,Ash);
            }
            Block(X,Y-10,Z-.20*R,.4*R,20,.4*R,Hub);
            Block(X,Y-14,Z-.09*R,.18*R,6,.18*R,Recess);
        };

        // Rain Forge. A high service main drops into the individual furnace bays.
        Face(-6000,-2000,1180,-800,80,Soot,Iron);
        Face(-6000,-2000,1180,80,900,Iron,Edge);
        for(int32 J=0;J<10;++J)
        {
            const double X=-5800.+400*J;
            Block(X,1070,-610,94,88,1340,Recess);
            Block(X,1052,-595,52,24,1320,Iron);
            for(int32 S : {-1,1})
                Strut(X,155,X+S*175,350,1060+S,28,Recess);
        }
        for(double Z : {-85.,164.,278.})
        {
            const double W=Z==164.?42.:25.;
            Block(-4000,972,Z,4000,54,W,Recess);
            Face(-6000,-2000,970,Z+W*.5,Z+W*.87,Iron,Ash);
            for(int32 J=0;J<16;++J)
                Block(-5875+250*J,959,Z-5,18,60,W+10,Ash);
        }
        auto Flue=[&](double X,double Y,double Z,double W,double H)
        {
            Block(X,Y,Z,W,W*.7,H,Recess);
            Face(X-W*.33,X+W*.19,Y-2,Z,Z+H,Iron,Ash);
            Face(X-W*.28,X-W*.14,Y-3,Z,Z+H,Ash,Edge);
            for(double F : {.19,.61,.94})
                Block(X,Y-7,Z+F*H,W+14,W*.8,13,Ash);
        };
        auto Hearth=[&](double X,double Y,double Z,double R)
        {
            // Recessed round-headed opening with a barred fire grate.
            Face(X-R,X+R,Y,Z-115,Z,Soot,Soot);
            for(int32 J=0;J<12;++J)
            {
                const double A0=J*UE_DOUBLE_PI/12.,A1=(J+1)*UE_DOUBLE_PI/12.;
                auto Lip=[&](double T,double Radius)
                {
                    return V(X+Radius*FMath::Cos(T),Y,Z+Radius*FMath::Sin(T));
                };
                Quad(Lip(A0,R+24),Lip(A1,R+24),Lip(A1,R),Lip(A0,R),J%2?Ash:Edge);
                Quad(Lip(A0,R),Lip(A1,R),Lip(A1,R*.52),Lip(A0,R*.52),Recess,Recess,Soot,Soot);
            }
            Face(X-.53*R,X+.53*R,Y+1,Z,Z+.53*R,Soot,Soot);
            Face(X-R+3,X+R-3,Y-2,Z-79,Z+1,Ember,Ember*.63f);
            for(int32 J=-2;J<=2;++J)
                Block(X+J*R*.36,Y-8,Z-80,8,8,85,Recess);
            for(int32 S : {-1,1})
                Block(X+S*(R+12),Y-1,Z-115,24,40,115,Ash);
            Block(X,Y-16,Z-95,2*R+72,50,16,Edge);
            Block(X,Y-9,Z+R-5,30,25,36,Lime);
        };
        auto Furnace=[&](double X,double W,double Z,bool Twin)
        {
            const double R=W*.5;
            Block(X,845,-480,W,150,Z+480,Iron);
            Block(X,829,-320,W+36,144,336,Recess);
            Block(X,808,13,W+52,160,22,Ash);
            for(int32 S : {-1,1})
            {
                Block(X+S*(R-16),812,-380,36,75,Z+377,Ash);
                Block(X+S*(R-18),802,Z-39,46,52,18,Edge);
                Flue(X+S*(R+51),888,-270,48,636);
            }
            Quad(V(X-R,840,Z),V(X+R,840,Z),V(X+R*.48,840,Z+99),V(X-R*.48,840,Z+99),
                 Iron,Iron,Ash,Ash);
            Block(X,801,Z-5,W+26,110,19,Edge);
            Block(X,815,Z+91,W*.56,91,23,Recess);
            Flue(X,866,Z+104,W*.42,446);
            if(Twin)
            {
                for(int32 S : {-1,1}) Hearth(X+S*R*.42,775,104,71);
                Block(X,751,-234,35,58,417,Ash);
                Block(X,745,113,48,70,51,Ember);
            }
            else Hearth(X,775,98,R*.5);
        };
        // Ribbed leather chambers between diverging wooden jaws.
        auto Bellows=[&](double X,int32 S)
        {
            Block(X,818,-350,326,92,379,Recess);
            Block(X,785,25,354,96,16,Ash);
            Block(X-S*179,815,76,104,76,41,Iron);
            for(int32 J=0;J<8;++J)
            {
                const double U=X+S*(-139.+35*J),T=U+35*S;
                const double H=21.+7*J;
                if(S>0)
                    Quad(V(U,796,95-H*.68),V(T,796,95-(H+7)*.68),
                         V(T,796,95+H+7),V(U,796,95+H),Recess,Iron,Ash,Recess);
                else
                    Quad(V(T,796,95-(H+7)*.68),V(U,796,95-H*.68),
                         V(U,796,95+H),V(T,796,95+H+7),Iron,Recess,Recess,Ash);
                Block(U,783,91-H*.68,10,24,H*1.68+8,Ash);
            }
            Strut(X-S*154,73,X+S*151,41,770,17,Edge);
            Strut(X-S*154,121,X+S*210,198,768,22,Edge);
            Block(X+S*143,758,34,20,69,161,Iron);
            Block(X+S*143,750,161,37,48,33,Ember);
            Strut(X+S*193,193,X+S*193,427,780,10,Iron);
        };
        Furnace(-5700,322,193,false);
        Bellows(-5200,1);
        for(int32 J=0;J<3;++J) Flue(-4890+J*99,860,-382,68,680+J*82);
        Drum(-4791,745,105,92,Ember);
        // A trip hammer hangs clear of its anvil beside the double furnace.
        Block(-4500,841,-261,114,98,297,Iron);
        Block(-4500,823,36,170,116,27,Edge);
        Block(-4500,831,126,118,109,49,Ash);
        Block(-4500,816,113,91,121,14,Recess);
        Block(-4500,868,175,49,63,231,Edge);
        Block(-4500,849,217,95,94,36,Iron);
        Block(-4500,845,220,104,102,11,Ember);
        Furnace(-4000,528,223,true);
        Bellows(-3405,-1);
        // A large flywheel and the offset crank distinguish the eastern bay.
        Block(-2850,885,-410,352,88,506,Recess);
        for(int32 S : {-1,1}) Strut(-2850,99,-2850+S*162,-172,843+S,36,Iron);
        Drum(-2850,762,99,178,Ember);
        Strut(-2923,40,-3160,104,735,16,Ash);
        Block(-2923,725,25,30,20,30,Ember);
        Furnace(-2280,308,176,false);

        // Tithe Deep. The distant wall steps down into open shaft mouths.
        Face(2000,6000,1190,-840,75,Soot,Recess);
        Face(2000,6000,1190,75,960,Recess,Ash);
        for(int32 J=0;J<8;++J)
        {
            const double X=2250.+J*500;
            const double H=J%3==1?125.:69.;
            Face(X-193,X+193,1150,-630,H,Soot,Recess*.8f);
            Block(X,1110,H,426,73,26,Iron);
            for(int32 S : {-1,1})
            {
                Block(X+S*198,1106,-494,30,56,H+494,Iron);
                Strut(X+S*192,H-117,X+S*80,H,1090,20,Iron);
            }
        }
        auto Timber=[&](double X,double Z,double Span)
        {
            for(int32 S : {-1,1})
            {
                const double U=X+S*Span;
                Block(U,915,-518,49,102,Z+518,Ash);
                Block(U+S*17,906,-466,11,23,Z+464,Iron);
                Strut(U,Z-121,U-S*124,Z,879,30,Edge);
                Block(U,866,Z-128,65,124,19,Recess);
                Block(U,864,Z-122,70,111,6,Patina);
                Block(U,894,-49,68,117,68,Iron);
                Block(U,890,15,76,120,16,Edge);
            }
            Block(X,873,Z,Span*2+89,141,38,Ash);
            Block(X,854,Z+32,Span*2+103,162,14,Edge);
            for(int32 S : {-1,1}) Block(X+S*Span,846,Z-8,34,37,58,Recess);
        };
        auto Chain=[&](double X,double Y,double Bottom,double Top,double Pitch)
        {
            // Broad and edge-on links interlock at their rounded ends.
            for(int32 J=0;Bottom+Pitch*J<Top;++J)
            {
                const double Z=Bottom+Pitch*J;
                if(J%2==0) Hoop(X,Y,Z,Pitch*.36,Pitch*.7,Pitch*.16,12,Edge);
                else Block(X,Y-3,Z-Pitch*.65,Pitch*.21,Pitch*.27,Pitch*1.3,Ash);
            }
        };
        auto Cage=[&](double X,double Z,double W,double H)
        {
            // Suspended lift, behind the far lane. The open middle reveals the shaft.
            const double R=W*.5;
            Block(X,761,Z-29,W+48,133,30,Ash);
            Block(X,753,Z-7,W+54,146,9,Patina);
            Block(X,782,Z+H,W+28,108,23,Edge);
            Block(X,788,Z+H+22,W+9,92,10,Iron);
            for(int32 S : {-1,1})
            {
                const double U=X+S*R;
                Block(U,776,Z,21,76,H,Ash);
                Block(U,744,Z-36,32,55,52,Recess);
                Block(U,739,Z-18,34,41,14,Patina);
                Strut(U,Z+H+21,X,Z+H+92,795+S,14,Ash);
                Strut(U,Z-27,U-S*54,Z-76,794,16,Iron);
            }
            Block(X,785,Z-84,W-94,82,15,Iron);
            Block(X,754,Z+H+78,43,78,28,Patina);
            Chain(X,725,Z+H+116,517,44);
        };
        auto Weight=[&](double X,double Z)
        {
            Chain(X,804,Z+139,465,32);
            Block(X,805,Z,83,68,124,Iron);
            for(int32 J=0;J<3;++J) Block(X,782,Z+6+J*39,97,78,30,Ash);
            Block(X,776,Z+111,105,96,14,Patina);
            Block(X,776,Z-9,105,96,14,Recess);
        };
        Timber(2300,181,218);
        Cage(2270,-72,239,136);
        Weight(2461,57);
        Timber(2835,126,200);
        Chain(2740,743,-342,502,56);
        Chain(2920,822,-404,464,29);
        Drum(2831,780,105,78,Patina);
        Timber(3330,236,188);
        Weight(3204,-93);
        Cage(3380,77,195,124);
        // The central headframe carries the largest skip on two full-height guides.
        Timber(4000,278,326);
        for(int32 S : {-1,1})
        {
            Strut(4000+S*330,-249,4000+S*233,293,856,42,Iron);
            Block(4000+S*216,841,-458,24,58,944,Edge);
            Chain(4000+S*273,741,-375,525,51);
        }
        Cage(4000,-47,378,133);
        Timber(4655,170,187);
        Weight(4590,28);
        Weight(4732,-42);
        Timber(5180,213,226);
        Cage(5180,21,304,127);
        Timber(5720,159,206);
        Chain(5596,821,-360,445,33);
        Chain(5830,819,-390,477,33);
        Drum(5713,766,113,122,Patina);
    }
