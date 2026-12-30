// Hideout-only commands are part of the same panel as the raid grid.
Art.Divider(Left,843,GridWidth,17);
auto Option=[&](float X,float Y,const TCHAR* K,const TCHAR* Name,float A=30.f) {
    Art.Key({Left+X,Y-15,A,30});
    Type(K,Left+X+A*.5f,Y,19,Paper,.5f);
    Type(Name,Left+X+A+8,Y,24,Silver);
};
Option(0,874,TEXT("Z"),TEXT("Dye")); Option(147,874,TEXT("X"),TEXT("Skin")); Option(290,874,TEXT("V"),TEXT("Build"));
Option(0,911,TEXT("T"),TEXT("Team")); Option(147,911,TEXT("P"),TEXT("Fit")); Option(290,911,TEXT("F3"),TEXT("Lab"),38);
const bool Over=P->MX>=DeployX && P->MX<=DeployX+DeployW && P->MY>=DeployY && P->MY<=DeployY+DeployH;
Art.Button({Left,DeployY,DeployW,DeployH},Over?FLinearColor(1.65f,1.6f,1.45f):FLinearColor::White);
Type(P->Preview?TEXT("Enter    /    Back to stash"):TEXT("Enter    /    Deploy"),Center,DeployY+DeployH*.5f,31,Paper,.5f);
