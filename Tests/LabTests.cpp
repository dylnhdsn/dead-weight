// Standalone C++20. Link with Source/DeadWeight/DWSim.cpp.
#include "DWLab.h"
#include <cstdio>
#include <cstdlib>

#define REQUIRE(X) do { if (!(X)) { std::fprintf(stderr,"LabTests.cpp:%d  %s\n",__LINE__,#X); std::exit(1); } } while(false)

namespace
{
using namespace DW;
void Run(Lab& L,Raid& R,int Frames,int Buttons=0)
{
    for(int I=0;I<Frames;++I) L.Step(R,Buttons);
}

// Measure neutral access with an actual lane change on independent copies.
int FirstFree(Raid Sim,int I)
{
    for(int N=1;N<=80;++N)
    {
        Raid Probe=Sim;
        Probe.Step(I?0:Far,I?Far:0);
        if(Probe.F[I].Act==Shift) return N;
        Sim.Step(0);
    }
    return -1;
}
void CheckContact(int Buttons,int Behavior,int Action,int ResultID,int RangeID=0)
{
    Lab L; Raid R; L.Reset(R);
    for(int I=0;I<Behavior;++I) L.Command(R,5);
    for(int I=0;I<RangeID;++I) L.Command(R,6);
    L.Step(R,Buttons);
    for(int I=0;I<75 && L.Last.ResultID==None;++I) L.Step(R,0);
    REQUIRE(L.Last.ResultID==ResultID && L.Last.MoveID==Action);
    REQUIRE(L.Last.Attacker==0 && L.Last.Defender==1);
    REQUIRE(L.Last.Damage==R.F[1].MaxHP-R.F[1].HP);
    const int A=FirstFree(R,0), B=FirstFree(R,1);
    REQUIRE(A>0 && B>0 && L.Last.Advantage==B-A);
    if(Action==Jab) REQUIRE(L.Last.Advantage==(ResultID==Block?2:4));
    if(Action==Bolt && RangeID==5) REQUIRE(A==1);
}
void Timing()
{
    CheckContact(Light,Lab::Idle,Jab,Hit);
    CheckContact(Light,Lab::Stand,Jab,Block);
    CheckContact(Heavy,Lab::Crouch,Cleave,Hit);
    CheckContact(Heavy,Lab::Stand,Cleave,Block);
    CheckContact(Light|Down,Lab::Crouch,Sweep,Block);
    CheckContact(Light|Down,Lab::Stand,Sweep,Hit);
    CheckContact(Shoot,Lab::Idle,Bolt,Hit,5);
    CheckContact(Cast,Lab::Stand,Pillar,Block,4);
    CheckContact(Grab,Lab::Stand,Throw,Hit);
    Lab L; Raid R; L.Reset(R);
    L.Step(R,Light); Run(L,R,3);
    REQUIRE(L.Recent(0).PhaseID==Lab::Startup);
    L.Step(R,0);
    REQUIRE(L.Recent(0).PhaseID==Lab::Active);
    for(int I=0;I<4;++I) { L.Step(R,0); REQUIRE(L.Recent(0).PhaseID==Lab::Frozen); }
    Run(L,R,2); REQUIRE(L.Recent(0).PhaseID==Lab::Active);
    Run(L,R,9); REQUIRE(L.Recent(0).PhaseID==Lab::Recovery);
    L.Step(R,0); REQUIRE(L.Recent(0).PhaseID==Lab::Ready);
    REQUIRE(L.Inputs[0].Frames==20 && L.Inputs[1].Buttons==Light);
    REQUIRE(L.Recent(0,20).Buttons==Light);
    Run(L,R,100); REQUIRE(L.Filled==Lab::Window && L.Recent(0,89).Buttons==0);
    REQUIRE(R.F[1].HP==R.F[1].MaxHP && L.Last.Damage>0);
}
void Behaviors()
{
    Raid R; Lab L; L.Reset(R);
    for(int I=0;I<3;++I) L.Command(R,5);
    L.Step(R,Light); Run(L,R,4);
    REQUIRE(L.Last.ResultID==Block);
    const int Free=FirstFree(R,1);
    Run(L,R,Free-1); REQUIRE(!R.F[1].Attacking());
    L.Step(R,0); REQUIRE(R.F[1].Act==Jab && R.F[1].Age==1);
    L.Command(R,5); L.Command(R,4);
    REQUIRE(L.Dummy==Lab::AfterHit);
    L.Step(R,Light); Run(L,R,24); REQUIRE(R.F[1].Act==StandGuard);
    L.Command(R,5); L.Command(R,4); Run(L,R,5);
    REQUIRE(L.Last.Attacker==1 && L.Last.Advantage==-4);
    L.Command(R,5); L.Command(R,5); REQUIRE(L.Dummy==Lab::Idle);
    L.Command(R,10); REQUIRE(R.F[2].Alive() && R.F[2].X>0);
    Run(L,R,145,Guard); REQUIRE(R.F[2].X!=118 || R.F[2].Attacking() || R.F[2].Think);
    L.Command(R,10); REQUIRE(!R.F[2].Alive() && !L.Rear);
}
void Tape()
{
    Raid R; Lab L; L.Reset(R);
    L.Command(R,9); REQUIRE(!L.Playback);
    L.Command(R,8); REQUIRE(L.Recording);
    const int Stream[]={Right,0,Down|Light,0,Guard};
    for(int K:Stream) L.Step(R,K);
    REQUIRE(R.F[1].Act==Sweep && R.F[0].Act==Still && L.Length==5);
    L.Command(R,8); REQUIRE(!L.Recording && R.Frame==0);
    L.Command(R,9); REQUIRE(L.Playback);
    for(int N=0;N<15;++N)
    {
        L.Step(R,Guard);
        REQUIRE(L.Recent(1).Buttons==Stream[N%5] && L.Recent(0).Buttons==Guard);
    }
    L.Command(R,4); REQUIRE(L.Cursor==0 && L.Playback && L.Length==5);
    L.Command(R,9); REQUIRE(!L.Playback);
    L.Command(R,8); Run(L,R,Lab::MaxTape+1);
    REQUIRE(L.Length==Lab::MaxTape && !L.Recording);
    L.Reset(R); REQUIRE(!L.Length && !L.Filled && !L.Playback);
}
void SetupAndEndurance()
{
    Raid R; Lab L; L.Reset(R);
    REQUIRE(R.Humans==3 && R.F[0].Bag==31 && R.F[1].Bag==31);
    for(int I=2;I<Count;++I) REQUIRE(!R.F[I].Alive());
    for(const auto& C:R.Chests) REQUIRE(!C.Items);
    for(int D:Lab::Ranges)
    {
        REQUIRE(R.F[0].X-R.F[1].X==D);
        L.Command(R,6);
    }
    REQUIRE(L.Range==0);
    L.Command(R,7); REQUIRE(!L.Boxes);
    R.F[1].HP=1; L.Step(R,Light); Run(L,R,4);
    REQUIRE(R.F[1].Alive() && R.F[1].HP==1200 && !L.Boxes);
    Run(L,R,11000,Use|Pair|Restart);
    REQUIRE(R.Frame==11000 && R.F[0].Alive() && !R.F[0].Partner);
    R.F[0].X=ExitX; R.F[0].Lane=2;
    Run(L,R,ExitTicks+3,Use); REQUIRE(R.F[0].Alive() && !R.F[0].Progress);
}
}
int main()
{
    Timing(); Behaviors(); Tape(); SetupAndEndurance();
    std::puts("Dead Weight lab tests passed.");
}
