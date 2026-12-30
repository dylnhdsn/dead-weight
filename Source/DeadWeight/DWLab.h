#pragma once

#include "DWSim.h"
#include <algorithm>
#include <cstdlib>

namespace DW
{
// One Step per live 60 Hz tick. All decisions, including playback and
// reversals, go through the ordinary input buffers in Raid::Step.
struct Lab
{
    enum Behavior { Idle, Stand, Crouch, Reverse, AfterHit, Pressure, Spar, BehaviorCount };
    enum Phase { Ready, Startup, Active, Recovery, Frozen, Blocking, Hurt, Guarding, Moving, PhaseCount };
    static constexpr int Window=90, MaxTape=600, InputRows=8;
    static constexpr int Ranges[]={90,120,156,185,360,570};
    static constexpr int Gear=Quarrel|Seal|Pommel|Bell|Crown;
    struct Tick { int PhaseID=Ready, Buttons=0, Action=Still, Age=0; };
    struct Hold { int Buttons=0, Frames=0; };
    struct Exchange
    {
        int ResultID=None, MoveID=Still, Advantage=0, Damage=0, Total=0, Hits=0;
        int Attacker=-1, Defender=-1, DI=0;
    };
    int Dummy=Idle, Range=0;
    bool Initialized=false, Boxes=true, Rear=false, Recording=false, Playback=false;
    int Tape[MaxTape]={}, Length=0, Cursor=0;
    Tick History[2][Window]={};
    Hold Inputs[InputRows]={};
    int Head=0, Filled=0, LastMove[2]={}, Quiet=0;
    bool Retaliate=false;
    Exchange Last;

    // Frames still denied before an ordinary neutral action, ignoring optional
    // cancels. Stagger's duration and stun count down together, not in sequence.
    static int Wait(const Unit& U)
    {
        return U.Freeze+((U.Stun || U.Act==Stagger) ? U.Stun : std::max(0,U.Duration-U.Age));
    }
    static int Classify(const Unit& U)
    {
        if(U.Stun) return U.Act==LowGuard || U.Act==StandGuard ? Blocking : Hurt;
        if(U.Attacking())
        {
            const auto& D=Moves[U.Act];
            return U.Age<D.Startup ? Startup : U.Age<D.Startup+D.Active ? Active : Recovery;
        }
        if(U.Act==StandGuard || U.Act==LowGuard) return Guarding;
        if(U.Act==Burst) return U.Age==1 ? Active : Recovery;
        return U.Walking || U.Act==Shift || U.Act==Air || U.Act==Duck || U.Act==Swap ? Moving : Ready;
    }
    const Tick& Recent(int Side,int Ago=0) const
    {
        return History[Side][(Head+Window-1-Ago)%Window];
    }
    void Reset(Raid& R)
    {
        *this=Lab{};
        Setup(R);
    }
    void Command(Raid& R,int Key)
    {
        switch(Key)
        {
        case 4: Recording=false; Setup(R); break;
        case 5:
            Playback=Recording=Retaliate=false;
            Dummy=(Dummy+1)%BehaviorCount;
            break;
        case 6:
            Range=(Range+1)%int(sizeof(Ranges)/sizeof(Ranges[0]));
            Recording=false; Setup(R); break;
        case 7: Boxes=!Boxes; break;
        case 8:
            Recording=!Recording;
            Playback=false;
            if(Recording) Length=0;
            Setup(R); break;
        case 9:
            if(Length>0)
            {
                Recording=false;
                Playback=!Playback;
                Setup(R);
            }
            break;
        case 10: Rear=!Rear; Recording=false; Setup(R); break;
        default: break;
        }
    }
    void Step(Raid& R,int LocalButtons)
    {
        R.Humans=3;
        const int Local=LocalButtons&~(Use|Restart|Pair|Tag);
        const bool WasRecording=Recording;
        const int A=Recording?0:Local;
        int B=0;
        if(Recording)
        {
            Tape[Length++]=B=Local;
            if(Length==MaxTape) Recording=false;
        }
        else if(Playback && Length)
        {
            B=Tape[Cursor];
            Cursor=(Cursor+1)%Length;
        }
        else B=DummyKeys(R);

        const int Keys[2]={A,B};
        const Unit Before[3]={R.F[0],R.F[1],R.F[2]};
        R.Step(A,B);
        for(int I=0;I<2;++I)
        {
            const auto& U=R.F[I];
            // The contact tick is active. Each subsequent skipped tick, even
            // the one which decrements the pause counter to zero, is hitstop.
            int State=Classify(U);
            if(Before[I].Freeze && U.Freeze==Before[I].Freeze-1 &&
               !(Before[I].Act!=Burst && U.Act==Burst)) State=Frozen;
            else if(Before[I].Stun && U.Stun==Before[I].Stun-1 && U.Act!=Burst)
                State=U.Act==StandGuard || U.Act==LowGuard ? Blocking : Hurt;
            if(U.Attacking()) LastMove[I]=U.Act;
            History[I][Head]={State,Keys[I],U.Act,U.Age};
        }
        Head=(Head+1)%Window;
        Filled=std::min(Window,Filled+1);
        if(Inputs[0].Buttons!=Local)
        {
            for(int I=InputRows-1;I>0;--I) Inputs[I]=Inputs[I-1];
            Inputs[0]={Local,0};
        }
        if(Inputs[0].Frames<9999) ++Inputs[0].Frames;

        bool Busy=false;
        for(int I=0;I<(Rear?3:2);++I)
        {
            const auto& U=R.F[I];
            Busy|=Wait(U)>0 || R.Shots[I].Life>0;
            if(U.Flash==16 && (U.Mark==Block || U.Mark==Hit || U.Mark==Counter || U.Mark==Punish))
            {
                if(I==1 && (Dummy==Reverse || Dummy==AfterHit)) Retaliate=true;
                const int Source=U.Owner;
                if(Source<0 || Source>=Count || (I!=0 && Source!=0)) continue;
                const int Other=I==0?Source:I;
                const int Damage=std::max(0,Before[I].HP-U.HP);
                const bool Follow=U.Chain>1 && Last.Defender==I && Last.Attacker==Source;
                Last={U.Mark,U.ImpactMove,Wait(R.F[Other])-Wait(R.F[0]),Damage,
                      Damage+(Follow?Last.Total:0),U.Mark==Block?0:U.Chain,
                      Source,I,U.Mark==Block?0:U.LastDI};
            }
        }
        if(Busy) Quiet=0;
        else if(Quiet<90 && ++Quiet==90)
        {
            for(auto& U:R.F) if(U.Alive()) { U.HP=U.MaxHP; U.Meter=100; }
            Retaliate=false;
        }
        if(!R.F[0].Alive() || !R.F[1].Alive() || (Rear && !R.F[2].Alive()) ||
           (WasRecording && !Recording)) Setup(R);
    }

private:
    void Setup(Raid& R)
    {
        Initialized=true;
        R.Reset(true);
        R.Humans=3;
        for(auto& Chest:R.Chests) Chest={};
        for(auto& ShotData:R.Shots) ShotData={};
        for(int I=0;I<Count;++I)
        {
            auto& U=R.F[I];
            U={};
            if(I>=2 && !(I==2 && Rear))
            {
                // The scene also draws inactive units unless explicitly hidden.
                U.Status=Escaped;
                continue;
            }
            U.X=U.Origin=I==0?0:I==1?-Ranges[Range]:118;
            U.Face=I==1?1:-1;
            U.Focus=I==0?1:0;
            U.Style=I;
            U.Lane=U.From=U.Dest=1;
            U.MaxHP=U.HP=1200;
            U.Bag=Gear;
        }
        Retaliate=false;
        Head=Filled=Quiet=Cursor=0;
        Last={};
        for(auto& M:LastMove) M=Still;
        for(auto& Entry:Inputs) Entry={};
        for(auto& Row:History) for(auto& Cell:Row) Cell={};
    }
    int DummyKeys(const Raid& R)
    {
        const Unit& U=R.F[1];
        switch(Dummy)
        {
        case Stand: return Guard;
        case Crouch: return Guard|Down;
        case Reverse:
            if(Retaliate && !Wait(U)) { Retaliate=false; return Light; }
            return Guard;
        case AfterHit: return Retaliate?Guard:0;
        case Pressure:
            if(Wait(U)) return 0;
            if(U.Lane!=R.F[0].Lane) return U.Lane<R.F[0].Lane?Far:Near;
            if(std::abs(U.X-R.F[0].X)>Moves[Jab].Reach) return U.X<R.F[0].X?Right:Left;
            return Light;
        case Spar: return R.AI(1);
        default: return 0;
        }
    }
};
}
