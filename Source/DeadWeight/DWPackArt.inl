// Included in ADWHUD::DrawHUD. Each item is one Canvas batch. The drawings use
// a 100-unit-wide portrait, with X measured from its centre and Y from the top.
auto DrawLoot = [&](int Slot, float CX, float CY, float W, float H, bool Rotated, float Opacity)
{
    if (!Canvas || W <= 0 || H <= 0 || Opacity <= 0 || Slot < 0 || Slot > 4) return;
    struct FDWLootInk
    {
        using V = FVector2D;
        using C = FLinearColor;
        TArray<FCanvasUVTri> Tris;
        V Origin, Right, Down;
        float Alpha = 1.f;
        static C Dye(uint32 RGB)
        {
            return C::FromSRGBColor(FColor(uint8(RGB >> 16), uint8(RGB >> 8), uint8(RGB)));
        }
        const C Ink=Dye(0x100f14), Coal=Dye(0x22212a), Iron=Dye(0x444351);
        const C Slate=Dye(0x777784), Silver=Dye(0xc9c4b8), Ivory=Dye(0xfff0cf);
        const C Bronze=Dye(0x72422a), Brass=Dye(0xb37a42), Gold=Dye(0xe9b869), Sun=Dye(0xffe2a1);
        const C Wine=Dye(0x471824), Hide=Dye(0x852a2f), Red=Dye(0xc54738), Rust=Dye(0xfd8b57);
        const C Deep=Dye(0x173339), Teal=Dye(0x3d7e7d), Mint=Dye(0x96dfc6);

        V Pixel(V A) const { return Origin + Right*A.X + Down*A.Y; }
        void Tri(V A, V B, V D, C Hue)
        {
            auto& T=Tris.AddDefaulted_GetRef();
            Hue.A=Alpha;
            T.V0_Pos=Pixel(A); T.V0_Color=Hue;
            T.V1_Pos=Pixel(B); T.V1_Color=Hue;
            T.V2_Pos=Pixel(D); T.V2_Color=Hue;
        }
        void Quad(V A, V B, V D, V E, C Hue)
        {
            Tri(A,B,D,Hue); Tri(A,D,E,Hue);
        }
        void Line(V A, V B, double Width, C Hue)
        {
            const V N=V(A.Y-B.Y,B.X-A.X).GetSafeNormal()*(Width*.5);
            Quad(A+N,B+N,B-N,A-N,Hue);
        }
        void Gem(V O, double Rx, double Ry, C Light, C Dark)
        {
            const V U(0,Ry);
            Tri(O-U,O+U,O-V(Rx,0),Light);
            Tri(O-U,O+V(Rx,0),O+U,Dark);
        }
        static V Dir(double Angle) { return V(FMath::Cos(Angle),FMath::Sin(Angle)); }
        // Cut metal catches more light on the upper left. Keep the facets angular.
        void Disc(V O, double Radius, int Steps, C Light, C Dark)
        {
            V Prev(0,-Radius);
            for(int I=1; I<=Steps; ++I)
            {
                const V Next=Dir(UE_DOUBLE_PI*(2.*I/Steps-.5))*Radius;
                double Shine=.5-(Prev.X+Prev.Y+Next.X+Next.Y)*.18/Radius;
                Shine=FMath::Clamp(Shine,0.,1.);
                Tri(O,O+Prev,O+Next,Dark+(Light-Dark)*float(Shine));
                Prev=Next;
            }
        }
        void Quiver()
        {
            // Three staggered flights. The pinions point out from the mouth.
            for(int I : {-1,1,0})
            {
                const V Nock(I*36.,I==0?6.:I<0?26.:37.);
                const V Shaft=(V(I*13.,145)-Nock).GetSafeNormal();
                const V Across(Shaft.Y,-Shaft.X);
                auto At=[&](double X,double Y) { return Nock+Shaft*Y+Across*X; };
                Line(Nock,At(0,120),9,Ink);
                Line(Nock,At(0,120),5.5,Brass);
                Line(At(-1,1),At(-1,114),1.8,Sun);
                for(double S : {-1.,1.})
                {
                    const C Plume=(I==0 ? (S<0?Ivory:Silver) : (S<0?Red:Hide));
                    Quad(At(0,16),At(S*12,4),At(S*11,42),At(0,59),Ink);
                    Quad(At(S,18),At(S*10,10),At(S*9,42),At(S,54),Plume);
                    for(double Y : {27.,39.})
                        Tri(At(S*11,Y-10),At(S*11,Y-4),At(S*2,Y+3),Wine);
                }
                Line(At(-4,64),At(4,64),5,Bronze);
                Line(At(-4,62),At(4,62),2.5,Gold);
            }
            // Stitched leather case, scuffed upper lip and a turned brass toe.
            Quad({-40,108},{39,102},{26,286},{-27,292},Ink);
            Quad({-36,113},{35,109},{22,284},{-23,288},Wine);
            Quad({-33,119},{13,114},{4,281},{-22,287},Hide);
            Tri({-31,122},{-21,124},{-21,275},Red);
            Line({21,116},{12,273},3,Bronze);
            for(int I=0; I<10; ++I)
                Line({21-I*.8,133.+I*13},{18-I*.8,138.+I*13},2,Gold);
            Quad({-41,104},{40,97},{39,120},{-40,128},Ink);
            Quad({-38,107},{37,101},{36,116},{-37,123},Brass);
            Quad({-38,107},{16,102},{9,118},{-37,123},Gold);
            Line({-38,109},{18,104},3,Sun);
            Quad({-29,265},{28,259},{25,288},{-25,294},Ink);
            Quad({-26,269},{24,264},{21,285},{-22,290},Brass);
            Tri({-26,269},{9,265},{-22,290},Gold);
            Line({-26,270},{18,266},3,Sun);
            // Crossed harness with a punched brass clasp.
            for(double S : {-1.,1.})
            {
                Line({-33*S,146},{29*S,219},19,Ink);
                Line({-33*S,146},{29*S,219},13,Coal);
                Line({-33*S,141},{29*S,214},2.4,Brass);
            }
            Gem({0,184},22,30,Ink,Ink);
            Gem({0,184},18,26,Sun,Brass);
            Gem({0,184},11,18,Deep,Coal);
            Gem({0,184},6,11,Mint,Teal);
        }
        void Seal()
        {
            // Broken octagonal stone with a carved, branching cinder rune.
            const V O(0,50);
            Disc(O,48,8,Ink,Ink);
            Disc(O,45,8,Silver,Iron);
            Disc(O,40,8,Iron,Coal);
            Disc(O,36,8,Gold,Bronze);
            Disc(O,33,8,Deep,Ink);
            for(double S : {-1.,1.})
            {
                Tri({S*33,16},{S*21,30},{S*30,19},Ink);
                Tri({S*41,62},{S*20,55},{S*40,66},Coal);
                Gem({S*38,50},4,7,Sun,Brass);
                Gem({S*15,77},3,4,Gold,Bronze);
            }
            Gem({0,11},5,7,Sun,Brass);
            Gem({0,89},5,7,Gold,Bronze);
            // The dark recess defines the branches even in a small square slot.
            for(bool Carve : {true,false})
            {
                const C Hue=Carve?Ink:Mint;
                const double Pen=Carve?8.:3.8;
                Line({0,26},{0,75},Pen,Hue);
                for(double S : {-1.,1.})
                {
                    Line({0,47},{S*16,33},Pen,Hue);
                    Line({0,64},{S*21,46},Pen,Hue);
                    Line({0,61},{S*12,70},Pen,Hue);
                }
            }
            Gem({0,51},11,15,Ink,Ink);
            Gem({0,51},8,12,Sun,Brass);
            Gem({0,51},4,7,Red,Wine);
        }
        void Falchion()
        {
            // The forward edge swells towards the point. The fuller follows the spine.
            const V Tip(30,4);
            const V Edge[]={{-24,287},{-23,204},{-29,105},{-23,64},{-1,32},Tip};
            const V Ridge[]={{-9,287},{-10,206},{-15,108},{-10,69},{5,39},Tip};
            const V Spine[]={{14,287},{14,204},{12,104},{13,71},{20,36},Tip};
            for(int I=0; I<5; ++I)
            {
                Line(Edge[I],Edge[I+1],5,Ink);
                Line(Spine[I],Spine[I+1],5,Ink);
                Quad(Edge[I],Edge[I+1],Ridge[I+1],Ridge[I],I==1?Silver:Ivory);
                Quad(Ridge[I],Ridge[I+1],Spine[I+1],Spine[I],I==1?Iron:Slate);
                Line(Spine[I],Spine[I+1],3,Silver);
            }
            Tri({-12,153},{13,103},{13,136},Slate);
            Tri({-8,240},{14,171},{14,195},Silver);
            Tri({-9,278},{-16,106},{-4,98},Coal);
            Tri({-16,106},{-11,68},{-4,98},Coal);
            Tri({-11,68},{22,15},{-4,98},Iron);
            Line({-7,219},{-9,125},1.9,Brass);
            for(double Y : {236.,255.,274.}) Gem({1,Y},5,8,Sun,Brass);
            // Oxblood wrap with recessed diagonal seams.
            Line({0,292},{0,377},26,Ink);
            Line({0,292},{0,377},20,Wine);
            Line({-3,292},{-3,377},11,Hide);
            for(int I=0; I<6; ++I)
            {
                const double Y=305.+I*11.;
                Line({-10,Y+7},{10,Y},4.4,Ink);
                Line({-9,Y+4},{5,Y-1},3,Red);
            }
            // Swept quillons and a jewel set into the rain guard.
            for(double S : {-1.,1.})
            {
                const double Rise=S<0?10.:-13.;
                Quad({0,277},{S*42,274+Rise},{S*47,298+Rise},{0,305},Ink);
                Quad({0,281},{S*38,279+Rise},{S*43,294+Rise},{0,300},Brass);
                Tri({0,281},{S*38,279+Rise},{0,294},Sun);
                Gem({S*39,285+Rise},8,15,Gold,Bronze);
            }
            Gem({0,289},22,29,Ink,Ink);
            Gem({0,289},18,24,Sun,Brass);
            Gem({0,289},11,17,Deep,Coal);
            Gem({0,289},6,10,Mint,Teal);
            Line({-13,368},{13,368},8,Gold);
            Gem({0,380},18,18,Ink,Ink);
            Gem({0,380},15,15,Sun,Brass);
            Gem({0,380},8,9,Red,Wine);
        }
        void Shield()
        {
            // Turned rim, dark enamel flutes and a cast bell as the shield boss.
            const V O(0,50);
            Disc(O,48,32,Ink,Ink);
            Disc(O,46,32,Ivory,Iron);
            Disc(O,43,32,Gold,Bronze);
            Disc(O,37,32,Coal,Ink);
            Disc(O,34,32,Slate,Coal);
            for(int I=0; I<12; ++I)
            {
                const double A=I*(UE_DOUBLE_PI/6.);
                const V R0=Dir(A), R1=Dir(A+.34);
                Tri(O,O+R0*34,O+R1*34,I%2==0?Deep:Iron);
                Gem(O+R0*40,2.9,2.9,Sun,Bronze);
            }
            Gem(O,27,37,Ink,Ink);
            Gem(O,24,33,Gold,Bronze);
            Gem(O,21,29,Wine,Hide);
            Disc({0,33},7,12,Sun,Brass);
            Disc({0,33},3,10,Wine,Ink);
            Disc({0,67},7,12,Ink,Ink);
            Disc({0,67},5,12,Sun,Brass);
            for(double S : {-1.,1.})
            {
                Quad({0,31},{S*13,40},{S*18,62},{0,64},Ink);
                Quad({0,35},{S*10,41},{S*15,61},{0,61},S<0?Gold:Brass);
                Tri({S*10,48},{S*22,63},{S*13,61},Ink);
                Tri({S*9,47},{S*19,60},{S*12,60},S<0?Gold:Brass);
            }
            Tri({-8,43},{-3,39},{-10,57},Ivory);
            Line({-22,63},{22,63},7,Ink);
            Line({-20,61},{20,61},4,Gold);
            Line({-19,60},{3,60},2,Sun);
        }
        void Helm()
        {
            // Backswept segmented horns, with light falling on their outer ridges.
            for(double S : {-1.,1.})
            {
                const V Tip(S*45,5);
                Quad({S*15,28},{S*36,24},{S*46,40},{S*24,56},Ink);
                Quad({S*30,31},Tip,{S*49,30},{S*46,42},Ink);
                Quad({S*19,31},{S*35,26},{S*44,39},{S*24,52},S<0?Silver:Slate);
                Quad({S*33,29},Tip,{S*46,30},{S*44,39},Silver);
                Tri(Tip,{S*46,30},{S*41,31},Ivory);
                Tri({S*44,38},{S*23,46},{S*24,52},Iron);
                Line({S*35,24},{S*46,29},2,Bronze);
                Line({S*32,31},{S*42,41},3,Bronze);
            }
            for(double S : {-1.,1.})
            {
                Quad({0,15},{S*29,31},{S*32,82},{0,98},Ink);
                Quad({0,20},{S*26,33},{S*26,61},{0,77},S<0?Slate:Iron);
                // The lower cheek plates leave a dark, tapered opening.
                Quad({S*30,48},{S*29,81},{S*7,92},{S*10,65},S<0?Silver:Slate);
                Tri({S*27,56},{S*26,79},{S*8,90},Iron);
                Tri({S*21,70},{S*18,82},{S*12,86},Coal);
                Quad({0,53},{S*28,47},{S*24,62},{0,72},Ink);
                Tri({S*6,61},{S*21,56},{S*10,63},Red);
                // Five tines of the crown interlock above the visor.
                Tri({0,45},{S*15,10},{S*24,42},Bronze);
                Tri({S*8,41},{S*15,10},{S*15,38},Sun);
                Tri({S*16,45},{S*30,21},{S*26,48},Gold);
                Quad({0,36},{S*32,31},{S*29,50},{0,58},Ink);
                Quad({0,39},{S*29,34},{S*26,47},{0,54},S<0?Gold:Brass);
                Line({0,40},{S*28,35},2.4,Sun);
                Gem({S*19,43},4,5,Bronze,Wine);
                // Faceted nasal guard.
                Tri({0,42},{S*8,57},{0,85},S<0?Silver:Iron);
            }
            Gem({0,29},10,26,Gold,Bronze);
            Gem({0,36},10,15,Sun,Brass);
            Gem({0,36},6,10,Red,Wine);
            Gem({-1,33},2,4,Rust,Red);
        }
    } Icon;

    Icon.Alpha=FMath::Min(Opacity,1.f);
    const double IW=Rotated?H:W, IH=Rotated?W:H;
    const double Length=Slot==0?300.:Slot==2?400.:100.;
    // Turn long items across the diagonal in square equipment sockets.
    const bool Compact=Length>100. && IH<1.55*IW;
    const double Sine=Compact?.70710678:0., Cosine=Compact?.70710678:1.;
    const double Width=Compact?132.:100.;
    const double Scale=FMath::Min(IW/(Width*Cosine+Length*Sine),IH/(Width*Sine+Length*Cosine));
    auto Axis=[&](double X,double Y)
    {
        return (Rotated?FVector2D(-Y,X):FVector2D(X,Y))*Scale;
    };
    Icon.Right=Axis(Cosine,Sine)*(Width/100.);
    Icon.Down=Axis(-Sine,Cosine);
    Icon.Origin=FVector2D(CX,CY)-Icon.Down*(Length*.5);
    Icon.Tris.Reserve(Slot==3?512:256);
    switch (Slot)
    {
        case 0: Icon.Quiver(); break;
        case 1: Icon.Seal(); break;
        case 2: Icon.Falchion(); break;
        case 3: Icon.Shield(); break;
        case 4: Icon.Helm(); break;
    }

    const FCanvasTileItem WhiteTile(FVector2D::ZeroVector,FVector2D(1.,1.),FLinearColor::White);
    FCanvasTriangleItem Batch(FVector2D::ZeroVector,FVector2D::ZeroVector,FVector2D::ZeroVector,WhiteTile.Texture);
    Batch.BlendMode=SE_BLEND_Translucent;
    Batch.TriangleList=MoveTemp(Icon.Tris);
    Canvas->DrawItem(Batch);
};
