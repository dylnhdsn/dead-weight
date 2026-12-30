    void East()
    {
        // Cross sections in XZ. Keep the broad side facing the lanes even when
        // the member slopes back towards its start, as on a roof's return.
        auto Beam=[this](double A,double B,double D,double E,double Y,double W,C Tint)
        {
            const double K=.5*W/FMath::Sqrt((D-A)*(D-A)+(E-B)*(E-B));
            const double U=(B-E)*K,T=(D-A)*K;
            this->Quad(V(A-U,Y,B-T),V(D-U,Y,E-T),V(D+U,Y,E+T),V(A+U,Y,B+T),Tint);
        };

        // Cinder Tithe. Vacant ground between the last houses gives a long
        // sightline to the ridge through the burnt frames and the toll gate.
        const C Ash=Paint(0xaaa9a7), Soot=Paint(0x616162);
        const C Char=Paint(0x737374), Render=Paint(0x979796), Tile=Paint(0x858585);
        const C Rust=Paint(0xac7556);
        this->Face(-14600,-10000,1710,-800,740,Ash,Paint(0xf0efed));
        for(int32 I=0;I<23;++I)
        {
            const double X=-14600.+200.*I;
            const double L=-99.+39.*FMath::Cos(I*.85)+27.*FMath::Sin(I*1.61);
            const double R=-99.+39.*FMath::Cos((I+1)*.85)+27.*FMath::Sin((I+1)*1.61);
            this->Quad(V(X,1540,-600),V(X+200,1540,-600),V(X+200,1540,R),V(X,1540,L),
                       Render,Render,Ash,Ash);
        }
        for(int32 I=0;I<15;++I)
        {
            const double X=-14440.+295.*I;
            const double H=-105.+(I*31)%69;
            const double W=75.+(I*23)%59;
            const C Haze=I%3==0 ? Ash : Ash*.87f;
            this->Face(X-W,X+W,1320,-500,H,Render,Haze);
            this->Quad(V(X-W,1320,H),V(X+W,1320,H),V(X+19,1320,H+89),V(X-10,1320,H+89),Haze);
            if(I%4!=1) this->Block(X-49,1310,H,24,34,97+(I%3)*26,Haze);
        }

        // Chimney breasts stand independently of the gutted buildings.
        auto Stack=[this,Char,Tile,Render](double X,double Y,double Top,double W)
        {
            this->Block(X,Y,-340,W+22,60,365,Tile);
            this->Block(X,Y-2,25,W,52,Top-25,Char);
            this->Block(X,Y-5,Top-20,W+7,59,7,Tile);
            this->Block(X,Y-8,Top-6,W+13,64,8,Render);
            this->Block(X-4,Y+1,Top+2,W*.56,30,10,Char);
        };
        auto Cottage=[this,&Beam,&Stack,Soot,Char,Render,Tile,Rust]
            (double X,double W,double Sill,double Peak,double Lean,int32 Damage,int32 Flue)
        {
            const double L=X-W,R=X+W,P=X+Lean;
            const double WallTop=Damage==2 ? Sill-71 : Sill;
            this->Face(L,R,914,-370,WallTop,Char,Render);
            this->Block(X,866,-342,2*W+8,63,231,Char);
            this->Block(X,855,-111,2*W+16,71,12,Tile);
            if(Damage!=2)
            {
                this->Quad(V(L,911,Sill),V(R,911,Sill),V(P+3,911,Peak),V(P-3,911,Peak),
                           Render,Render,Tile,Tile);
                this->Block(X,884,Sill-8,2*W+31,34,12,Char);
                this->Block(P,888,Sill,10,25,Peak-Sill-4,Char);
                this->Face(P-23,P+23,880,Sill+14,Sill+47,Soot,Char);
                this->Block(P,874,Sill+14,6,12,33,Tile);
                this->Block(P,873,Sill+8,55,14,6,Tile);
                for(int32 J=-1;J<=1;++J)
                {
                    const double Post=X+J*(W-12);
                    this->Block(Post,896,-99,13,21,Sill+99,Char);
                    if(J==0) continue;
                    const double U=X+J*W*.48;
                    this->Face(U-27,U+27,905,-74,Sill-22,Soot,Char);
                    this->Block(U,894,-74,6,15,Sill+52,Tile);
                    this->Block(U,888,-80,64,24,7,Tile);
                }
                Beam(L+17,Sill-72,L+77,Sill-6,889,10,Char);
                Beam(R-17,Sill-72,R-77,Sill-6,889,10,Char);
            }
            else
            {
                // Broken tie beam and upright studs remain after a roof fall.
                this->Block(X,881,WallTop-8,2*W,37,9,Char);
                for(int32 J=-2;J<=2;++J)
                {
                    const double U=X+J*(W-12)*.5;
                    this->Block(U,873,WallTop,14,20,27+((J+2)*37)%83,Char);
                }
                Beam(L+13,WallTop+86,R-48,WallTop+11,864,13,Soot);
                Beam(L-9,Sill-7,L+W*.53,Peak-46,863,15,Char);
                Beam(L+17,WallTop+3,L+W*.53,Peak-46,862,9,Char);
            }
            if(Damage!=2)
            {
                // The pitch and ridge length vary independently of the wall.
                const double Eave=Sill-13;
                this->Quad(V(L-17,865,Eave),V(L+6,865,Eave),V(P+9,865,Peak+3),V(P-7,865,Peak+12),Char);
                if(Damage==0)
                {
                    this->Quad(V(R-7,865,Eave),V(R+17,865,Eave),V(P+7,865,Peak+12),V(P-9,865,Peak+3),Char);
                    Beam(P,Peak+11,R+17,Eave+4,861,5,Render);
                }
                else
                {
                    Beam(P,Peak+5,P+W*.31,Peak-22,862,13,Char);
                    Beam(R+12,Eave+3,R-W*.32,Sill+19,862,12,Char);
                }
                Beam(L-16,Eave+4,P,Peak+11,860,5,Render);
            }
            if(Flue!=0) Stack(X+Flue*W*.68,827,Peak+(Damage==0?21:53),Damage==2?53:34);
            if(Damage==1) this->Face(X-23,X+23,853,-74,-66,Rust*.75f,Rust);
        };
        auto Snag=[&Beam,Char](double X,double Top,int32 Dir)
        {
            const double U=X+Dir*14;
            Beam(X,-266,X,Top-88,788,22,Char);
            Beam(X,Top-95,U,Top+1,787,15,Char);
            Beam(U,Top,U-Dir*8,Top+41,786,9,Char);
            Beam(X,Top-91,X-Dir*57,Top-37,785,11,Char);
            Beam(X-Dir*55,Top-39,X-Dir*62,Top+11,784,7,Char);
            Beam(U-Dir*5,Top-28,U+Dir*47,Top+9,784,8,Char);
            Beam(U+Dir*44,Top+7,U+Dir*65,Top+6,783,5,Char);
        };
        Cottage(-14375,180,27,166,-29,0,-1);
        Cottage(-13962,175,8,134,6,2,1);
        Snag(-13703,85,-1);

        // Twin customs towers frame a 264 cm opening at the extraction mark.
        // The single folded rust pennant on each pier faces the empty centre.
        for(int32 Side : {-1,1})
        {
            const double X=-13300.+Side*216.;
            this->Block(X,825,-360,153,123,474,Tile);
            this->Block(X,801,-340,162,84,278,Char);
            this->Block(X,795,-62,168,103,14,Render);
            this->Block(X,805,105,174,130,15,Render);
            this->Quad(V(X-96,803,120),V(X+96,803,120),V(X+17,803,228),V(X-17,803,228),Char);
            this->Block(X,793,228,36,64,9,Render);
            for(int32 J : {-1,1})
            {
                this->Block(X+J*62,799,-48,15,30,153,Render);
                this->Face(X+J*17-7,X+J*17+7,820,41,87,Soot,Char);
            }
            const double FlagX=X-Side*59;
            this->Block(FlagX,764,89,57,41,7,Soot);
            this->Face(FlagX-19,FlagX+19,762,-3,89,Rust*.81f,Rust);
            this->Quad(V(FlagX-2,762,-25),V(FlagX+2,762,-25),V(FlagX+19,762,-3),V(FlagX-19,762,-3),Rust*.81f);
            Beam(X-Side*68,42,X-Side*133,110,779,14,Char);
        }
        this->Block(-13300,784,105,320,48,14,Char);
        this->Block(-13300,780,118,330,52,6,Render);
        this->Block(-13300,769,94,37,35,35,Rust);

        Cottage(-12765,165,33,148,10,1,-1);
        Cottage(-12373,182,2,119,-15,0,0);
        // The kiln's paired stacks rise above a half-collapsed drying shed.
        Cottage(-11941,208,19,123,19,2,0);
        Stack(-11990,809,216,63);
        Stack(-11891,820,167,46);
        this->Block(-11939,776,-294,243,70,309,Tile);
        this->Block(-11939,773,15,256,83,10,Render);
        for(int32 I=-1;I<=1;++I)
        {
            const double X=-11939.+I*72.;
            this->Face(X-23,X+23,771,-103,-8,Soot,Char);
            this->Face(X-19,X+19,769,-53,-42,Rust*.71f,Rust);
        }
        Snag(-11621,116,1);
        Cottage(-11363,176,30,188,-24,0,-1);
        Cottage(-10923,209,4,130,15,1,1);
        Cottage(-10480,171,11,146,-10,2,-1);
        Snag(-10252,76,-1);
        Stack(-10103,818,147,52);

        // Hide Chapel. A quiet lower dado sits behind the combatants. The
        // three centre lights are recessed into the splayed walls of the apse.
        const C Mortar=Paint(0x777879), Stone=Paint(0x999a9a), Edge=Paint(0xaaa9a8);
        const C Glass=Paint(0xcacbcc), Lead=Paint(0x838688), Blue=Paint(0x83a3af);
        this->Face(-10000,-6000,1190,-750,810,Soot,Stone);
        for(int32 Side : {-1,1})
        {
            const double X=-8000.+Side*1250.;
            this->Face(X-750,X+750,1050,-460,510,Char,Stone);
            this->Block(X,970,-389,1500,96,288,Mortar);
            this->Block(X,962,-101,1500,103,12,Stone);
        }
        this->Quad(V(-8500,1050,-420),V(-8230,1148,-420),V(-8230,1148,485),V(-8500,1050,485),Char,Mortar,Stone,Lead);
        this->Quad(V(-7770,1148,-420),V(-7500,1050,-420),V(-7500,1050,485),V(-7770,1148,485),Mortar,Char,Lead,Stone);
        this->Face(-8230,-7770,1148,-420,485,Mortar,Stone);

        // Each arch is a sequence of vertical strips, avoiding a flat lintel
        // above the pointed opening. The spring and crown vary independently.
        auto Light=[this,&Beam,Lead,Edge,Stone](double X,double Y,double R,double BaseZ,
                       double Spring,double Crown,C Pane)
        {
            this->Face(X-R,X+R,Y,BaseZ,Spring-1,Pane*.71f,Pane);
            for(int32 Side : {-1,1})
            {
                this->Block(X+Side*(R+4),Y-9,BaseZ,10,15,Spring-BaseZ+2,Lead);
                this->Block(X+Side*(R+10),Y-12,BaseZ,4,17,Spring-BaseZ+1,Edge);
            }
            for(int32 J=-7;J<7;++J)
            {
                const double A=J/7., B=(J+1)/7.;
                const double L=X+R*A*(2.-FMath::Abs(A)), H=Crown-(Crown-Spring)*FMath::Abs(A);
                const double U=X+R*B*(2.-FMath::Abs(B)), T=Crown-(Crown-Spring)*FMath::Abs(B);
                this->Quad(V(L,Y,Spring-1),V(U,Y,Spring-1),V(U,Y,T),V(L,Y,H),Pane);
                Beam(L,H,U,T,Y-6,10,Lead);
                Beam(L,H+4,U,T+4,Y-8,3,Edge);
            }
            this->Block(X,Y-14,BaseZ-9,R*2+34,29,9,Stone);
        };
        auto Wheel=[&Beam,Lead,Blue](double X,double Y,double Z,double R)
        {
            for(int32 J=0;J<24;++J)
            {
                const double A=J*UE_DOUBLE_PI/12., B=(J+1)*UE_DOUBLE_PI/12.;
                const double U=FMath::Cos(A), T=FMath::Sin(A);
                const double D=FMath::Cos(B), E=FMath::Sin(B);
                Beam(X+R*U,Z+R*T,X+R*D,Z+R*E,Y,6,Lead);
                Beam(X+.32*R*U,Z+.32*R*T,X+.32*R*D,Z+.32*R*E,Y-1,4,Blue);
                if(J%3==0) Beam(X+.3*R*U,Z+.3*R*T,X+R*U,Z+R*T,Y-2,4,Lead);
            }
        };
        auto Pier=[this,Stone,Mortar,Edge](double X)
        {
            this->Block(X,834,-370,98,164,415,Mortar);
            this->Block(X,802,-354,64,62,399,Stone);
            this->Block(X,787,-345,24,42,402,Edge);
            this->Block(X,762,-359,118,108,288,Stone);
            this->Block(X,759,-71,129,114,13,Edge);
            this->Block(X,778,-58,92,77,12,Mortar);
            this->Block(X,773,37,82,93,13,Stone);
            this->Block(X,767,50,107,115,11,Mortar);
            this->Block(X,762,61,124,143,9,Edge);
            for(int32 Side : {-1,1})
                this->Block(X+Side*28,794,-46,9,16,83,Edge);
        };
        // Six smaller bays, from the sealed entry to the paired choir stalls.
        // Centres fall half a bay off the major buttress grid.
        for(int32 J : {0,1,2,5,6,7})
        {
            const double X=-9750.+500.*J;
            const bool Blind=J==0 || J==6;
            const bool Pair=J==2 || J==5;
            if(Pair)
            {
                for(int32 Side : {-1,1})
                {
                    const double U=X+Side*75.;
                    Light(U,993,55,-67,52,126,Glass*.9f);
                    this->Block(U,969,-67,7,28,136,Lead);
                    this->Block(U,964,16,108,18,5,Blue);
                    Beam(U,66,U-30,91,968,5,Lead);
                    Beam(U,66,U+30,91,968,5,Lead);
                }
            }
            else if(Blind)
            {
                Light(X,989,125,-245,25,147,Char);
                Light(X,962,91,-238,12,109,Mortar);
                this->Block(X,939,-236,8,32,343,Char);
                for(int32 Side : {-1,1})
                    this->Block(X+Side*49,935,-21,68,33,7,Stone);
            }
            else
            {
                Light(X,996,111,-71,51,157,Glass);
                Wheel(X,966,73,46);
                for(int32 Side : {-1,1})
                {
                    this->Block(X+Side*42,971,-71,7,28,124,Lead);
                    Beam(X+Side*42,42,X+Side*103,69,970,5,Lead);
                    Beam(X+Side*42,16,X,32,969,5,Blue);
                }
            }
            for(int32 Side : {-1,1})
            {
                const double U=X+Side*250;
                this->Rib(V(U,791,70),-Side,250,174,41,16,Stone);
                this->Rib(V(U-Side*51,869,41),-Side,199,168,17,16,Edge);
            }
        }
        for(int32 J : {1,2,3,5,6,7}) Pier(-10000.+J*500.);
        for(int32 Side : {-1,1})
        {
            const double EndX=-8000.+Side*1960.;
            this->Block(EndX,769,-370,80,300,890,Stone);
            this->Block(EndX,753,-352,47,27,862,Edge);
            this->Block(EndX,743,45,78,68,22,Mortar);
            const double X=-8000.+Side*306.;
            Light(X,1006,81,-109,30,125,Glass*.89f);
            this->Block(X,981,-109,8,29,157,Lead);
            Beam(X,45,X-42,73,980,6,Lead);
            Beam(X,45,X+42,73,980,6,Lead);
            this->Block(X,978,-3,160,24,7,Blue);
            this->Rib(V(-8000.+Side*500,812,70),-Side,500,222,54,16,Stone);
            this->Rib(V(-8000.+Side*500,839,70),-Side,304,179,27,16,Edge);
            this->Block(-8000.+Side*196,896,-350,34,117,595,Stone);
            this->Block(-8000.+Side*196,885,30,50,123,12,Edge);
        }
        Light(-8000,1040,162,-129,60,205,Glass);
        Wheel(-8000,985,78,66);
        for(int32 Side : {-1,1})
        {
            const double X=-8000.+Side*64;
            this->Block(X,993,-129,10,52,187,Lead);
            Beam(X,52,-8000.+Side*142,99,991,7,Lead);
            Beam(X,9,-8000,30,991,7,Lead);
            this->Block(-8000.+Side*113,989,-129,6,54,209,Blue);
        }
        this->Block(-8000,997,-129,8,48,147,Lead);
        this->Block(-8000,847,-331,441,113,273,Mortar);
        this->Block(-8000,832,-58,459,132,12,Stone);
        this->Block(-8000,813,-46,276,147,38,Stone);
        this->Block(-8000,805,-8,303,158,9,Edge);
        this->Face(-8036,-7964,802,-53,0,Blue*.73f,Blue);
    }
