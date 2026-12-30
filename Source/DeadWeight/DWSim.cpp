#include "DWSim.h"
#include <algorithm>
#include <cstdlib>
#include <utility>

namespace DW
{
static int Sign(int V) { return V < 0 ? -1 : 1; }
static void Dec(int& V) { if (V>0) --V; }
static void Cue(Unit& U, int Type) { U.Mark=Type; U.Flash=16; }
static void Start(Unit& U,int Action,int Ticks)
{
    U.Act=Action; U.Duration=Ticks; U.Age=0; U.Contact=0; U.Victim=-1;
    U.Z=0; U.Walking=0;
}

void Raid::Reset(bool Training)
{
    Frame=0;
    for (auto& S : Shots) S={};
    for (auto& C : Chests) C={};
    const int Spots[Count][4]={
        {-350,1,1200,0}, {480,1,1200,1}, {-810,1,270,2}, {1230,1,430,3},
        {-1710,0,420,3}, {2210,2,540,3}, {-120,2,280,2}, {870,0,310,2},
        {-2390,2,310,2}, {2960,1,370,2}
    };
    for(int I=0;I<Count;++I)
    {
        Unit& U=F[I]; U={};
        U.X=U.Origin=Spots[I][0]; U.Face=-Sign(U.X); U.From=U.Dest=U.Lane=Spots[I][1];
        U.HP=U.MaxHP=Spots[I][2]; U.Style=Spots[I][3];
        if(I>=2) U.Bag=U.Style==3?Bell:Seal;
        U.Think=50+I*9;
    }
    Chests[0]={-267,1,Pommel}; Chests[1]={245,0,Quarrel}; Chests[2]={-646,2,Seal};
    Chests[3]={935,2,Bell}; Chests[4]={-1390,1,Quarrel}; Chests[5]={1410,0,Seal};
    Chests[6]={1830,1,Crown}; Chests[7]={-2120,0,Crown}; Chests[8]={-995,0,Bell};
    Chests[9]={551,1,Pommel};
    if(Training) { F[0].Bag=31; F[1].X=-210; F[2].X=-480; }
}

int Raid::Enemy(int I, int Direction, bool Across) const
{
    int Best=-1, MinDist=99999;
    for(int J=0;J<Count;++J)
    {
        if (I==J || (I>=2 && J>=2) || !F[J].Alive()) continue;
        int Gap=std::abs(F[I].Lane-F[J].Lane);
        if(!Across && Gap) continue;
        int DX=F[J].X-F[I].X, D=std::abs(DX)+Gap*780;
        if(Direction && DX*Direction<=0) continue;
        if(D<MinDist) { MinDist=D; Best=J; }
    }
    return Best;
}
int Raid::CacheAt(int I) const
{
    for(int C=0;C<Caches;++C)
        if(Chests[C].Items && Chests[C].Lane==F[I].Lane && std::abs(F[I].X-Chests[C].X)<=100) return C;
    return -1;
}
bool Raid::AtGate(int I) const
{
    return (F[I].Lane==0 && std::abs(F[I].X+ExitX)<115) ||
           (F[I].Lane==2 && std::abs(F[I].X-ExitX)<115);
}
void Raid::Drop(int I)
{
    Unit& U=F[I];
    if(!U.Bag) return;
    for(auto& C:Chests) if(!C.Items)
    {
        C={U.X,U.Lane,U.Bag}; U.Bag=0; return;
    }
    int Best=0;
    for(int J=1;J<Caches;++J)
        if(std::abs(Chests[J].X-U.X)<std::abs(Chests[Best].X-U.X)) Best=J;
    Chests[Best].Items|=U.Bag; U.Bag=0;
}

int Raid::AI(int I) const
{
    auto& U=F[I];
    int J=Enemy(I,0,I==1);
    if(J<0 || Frame<100 || !U.Alive()) return 0;
    auto& V=F[J]; int D=std::abs(V.X-U.X);
    if(I>=2 && D>640) return 0;
    // Release edge-triggered commands while committed. Otherwise a rival that
    // needs to cross two lanes keeps holding Far and stalls after the first hop.
    if(U.Attacking() || U.Stun || U.Freeze || U.Act==Shift || U.Act==Burst || U.Act==Swap) return 0;
    if(I==1 && CacheAt(I)>=0 && !(U.Bag&Chests[CacheAt(I)].Items)) return Use;
    if(U.Lane!=V.Lane && D<440 && I==1) return U.Lane<V.Lane?Far:Near;
    int Seed=(Frame/22+I*7)%10;
    if(D<193 && V.Attacking() && Seed<4 && V.Age>3) return Guard|(V.Act==Sweep?Down:0);
    if(!U.Think && D<157) {
        if(Seed==1 && D<95 && I==1) return Grab;
        if(Seed<4 || D>Moves[Jab].Reach || U.Style==3) return Heavy;
        return Seed<7?(Down|Light):Light;
    }
    if(D>112 && (I==1 || Frame%6<4)) return V.X>U.X?Right:Left;
    if(U.Think>12 && Seed==5) return Guard;
    return 0;
}

void Raid::Step(int A, int B)
{
    ++Frame;
    int Keys[Count]={}, Press[Count]={};
    for(int I=0;I<Count;++I)
        Keys[I]=I<2 && (Humans&(1<<I)) ? (I?B:A) : AI(I);

    for(int I=0;I<Count;++I)
    {
        Unit& U=F[I]; int K=Keys[I];
        Press[I]=K&~U.Prev; U.Prev=K;
        if(!U.Alive()) { if(U.Age<60) ++U.Age; continue; }
        Dec(U.Flash); Dec(U.Cool); Dec(U.Mana); Dec(U.Inv); Dec(U.Think); Dec(U.Lock);
        if(Frame%12==0 && U.Meter<100) ++U.Meter;
        if(!U.Flash) U.Mark=None;
        if(Press[I]&(Light|Heavy|Jump|Grab|Shoot|Cast|Near|Far|Tag))
        { U.Queue=Press[I]|(K&Down); U.TTL=6; }
        else if(U.TTL && !--U.TTL) U.Queue=0;
        if((Press[I]&Break) && U.Meter>=60 && U.Act!=Burst)
        {
            U.Stun=U.Freeze=0; U.Meter-=60; U.Inv=16;
            Start(U,Burst,21); U.Queue=0;
        }
        if(U.Freeze) { --U.Freeze; continue; }
        if(U.Stun) { --U.Stun; ++U.Age; continue; }
        U.Owner=-1; U.Extra=0;
        if(U.Age>=U.Duration || U.Act==StandGuard || U.Act==LowGuard || U.Act==Stagger) Start(U,Still,0);
        bool Cancel=U.Act==Jab && U.Contact && U.Age<=11 && (U.Queue&(Heavy|Shoot|Cast));
        if(!U.Duration || Cancel)
        {
            int J=Enemy(I);
            if((Press[I]&Switch) && !Cancel) {
                U.Face=-U.Face; U.Focus=Enemy(I,U.Face); U.Lock=42;
            }
            bool Valid=U.Focus>=0 && F[U.Focus].Alive() && F[U.Focus].Lane==U.Lane;
            if(!U.Lock && !Cancel)
            {
                if(!Valid || std::abs(F[U.Focus].X-U.X)>360 ||
                   (J>=0 && F[J].Attacking() && !F[U.Focus].Attacking())) U.Focus=J;
                if(U.Focus>=0 && std::abs(F[U.Focus].X-U.X)<560) U.Face=Sign(F[U.Focus].X-U.X);
                else if(K&(Left|Right)) U.Face=K&Left?-1:1;
            }
            if(!Valid && U.Lock && !(Press[I]&Switch)) U.Focus=Enemy(I,U.Face);
            int Q=U.Queue, M=Still;
            if(Q&Grab) M=Throw;
            else if((Q&Shoot) && (U.Bag&Quarrel) && !Shots[I].Life) M=Bolt;
            else if((Q&Cast) && (U.Bag&Seal) && !Shots[I].Life && !U.Mana) M=Pillar;
            else if(Q&Heavy) M=Cleave;
            else if(Q&Light) M=(Q&Down)?Sweep:Jab;
            if((Press[I]&Pair) && I<2 && Frame<=180 && !U.Partner && U.HP==U.MaxHP)
            { U.Partner=1; U.HP=U.MaxHP=U.Reserve=700; }
            if(M)
            {
                Start(U,M,Moves[M].Length()); U.Lock=U.Duration;
                if(I>=2 || !(Humans&(1<<I))) U.Think=U.Duration+(I==1?18:36)+(Frame%26);
            }
            else if(!Cancel)
            {
                int D=((K&Right)!=0)-((K&Left)!=0);
                if((Q&Tag)&&U.Partner && U.Reserve>0 && !U.Cool) Start(U,Swap,22);
                else if((Q&(Far|Near)) && U.Lane!=(Q&Far?2:0)) {
                    U.From=U.Lane; U.Dest=U.Lane+((Q&Far)?1:-1); Start(U,Shift,18);
                }
                else if(Q&Jump) Start(U,Air,40);
                else if(K&Guard) Start(U,(K&Down)?LowGuard:StandGuard,0);
                else if(K&Down) Start(U,Duck,0);
                else if((Press[I]&Use) && I<2 && CacheAt(I)>=0) {
                    auto& C=Chests[CacheAt(I)]; U.LastItem=C.Items; U.Bag|=C.Items; C.Items=0; Cue(U,Loot);
                }
                else if((K&Use) && I<2 && AtGate(I)) Start(U,Channel,0);
                else {
                    U.Walking=D; U.X+=D*(I>=2?3:I==1 && !(Humans&2)?4:7);
                }
            }
            U.Queue=0;
        }
        ++U.Age;
        if(U.Act==Shift && U.Age==9) { U.Lane=U.Dest; U.Focus=-1; U.Lock=0; }
        if(U.Act==Swap && U.Age==12) {
            std::swap(U.HP,U.Reserve); U.Partner=3-U.Partner; U.Cool=300; Cue(U,Change);
        }
        if(U.Act==Air) { U.Z=U.Age*(40-U.Age)/2; U.X+=(((K&Right)!=0)-((K&Left)!=0))*6; }
        if(U.Act==Bolt && U.Age==Moves[Bolt].Startup) Shots[I]={U.X+U.Face*45,U.Lane,U.Face*15,66,0};
        if(U.Act==Pillar && U.Age==Moves[Pillar].Startup) {
            int D=U.Focus<0?315:std::clamp(std::abs(F[U.Focus].X-U.X),80,570);
            Shots[I]={U.X+U.Face*D,U.Lane,0,40,0}; U.Mana=135;
        }
        U.X=std::clamp(U.X,-Edge,Edge);
    }

    // Freeze all attack and defense states before resolving any impacts. A trade
    // must survive even if the first hit in array order would have killed.
    Unit Snap[Count]; std::copy_n(F,Count,Snap);
    struct Contact { int Source, MoveID, Facing; };
    Contact Hits[Count][Count*2]; int N[Count]={};
    for(int I=0;I<Count;++I)
    {
        const Unit& U=Snap[I]; Shot& S=Shots[I];
        if(S.Life) { --S.Life; S.X+=S.DX; }
        for(int J=0;J<Count;++J)
        {
            auto& V=Snap[J]; if(I==J || (I>=2 && J>=2) || !V.Alive() || V.Inv) continue;
            if(S.Life && V.Lane==S.Lane && !(S.Touched&(1<<J)) &&
              (S.DX ? (std::abs(S.X-V.X)<44 && V.Z<94) : (S.Life<=9 && std::abs(S.X-V.X)<=86)))
            {
                Hits[J][N[J]++]={I,S.DX?Bolt:Pillar,S.DX?Sign(S.DX):Sign(V.X-U.X)};
                S.Touched|=1<<J; if(S.DX) S.Life=0;
            }
            if(!U.Alive() || U.Freeze || U.Lane!=V.Lane || (U.Contact&(1<<J))) continue;
            int DX=(V.X-U.X)*U.Face;
            if(U.Act==Burst && U.Age==1 && std::abs(DX)<268) {
                Hits[J][N[J]++]={I,Burst,Sign(V.X-U.X)}; continue;
            }
            if(!U.Attacking() || U.Act==Bolt || U.Act==Pillar) continue;
            auto M=Moves[U.Act];
            if(U.Age<M.Startup || U.Age>=M.Startup+M.Active || DX<0 || DX>M.Reach) continue;
            if(V.Z>(U.Act==Sweep?32:U.Act==Throw?0:U.Act==Cleave?184:114)) continue;
            if(U.Act==Throw && V.Stun) continue;
            Hits[J][N[J]++]={I,U.Act,U.Face}; F[I].Contact|=1<<J;
        }
    }
    int Finisher[Count]={};
    for(int J=0;J<Count;++J)
    {
        Finisher[J]=-1;
        if(!N[J]) continue;
        Unit& V=F[J]; const Unit& Old=Snap[J];
        int Primary=Old.Owner>=0?Old.Owner:Old.Focus;
        // Resolve the marked threat first. Hits are gathered before any damage,
        // so a lethal trade still connects in both directions. A delayed spell
        // cannot override a simultaneous melee read from the same caster.
        auto IsRanged=[](int M){ return M==Bolt || M==Pillar; };
        std::sort(Hits[J],Hits[J]+N[J],[&](const Contact& L,const Contact& R) {
            if((L.MoveID==Burst)!=(R.MoveID==Burst)) return R.MoveID==Burst;
            if((L.Source==Primary)!=(R.Source==Primary)) return L.Source==Primary;
            if(IsRanged(L.MoveID)!=IsRanged(R.MoveID)) return !IsRanged(L.MoveID);
            if(L.Facing!=R.Facing) return L.Facing==-Old.Face;
            int LD=std::abs(Snap[L.Source].X-Old.X), RD=std::abs(Snap[R.Source].X-Old.X);
            if(LD!=RD) return LD<RD;
            if(L.MoveID!=R.MoveID) return L.MoveID>R.MoveID;
            return L.Source<R.Source;
        });
        if(Primary<0) Primary=Hits[J][0].Source;
        bool Resolved=false, Pulsed=false;
        for(int H=0;H<N[J];++H)
        {
            auto [I,M,Dir]=Hits[J][H]; bool Other=I!=Primary || Resolved;
            Unit& U=F[I]; auto& At=Snap[I];
            if(M==Burst) {
                if(Pulsed) continue;
                Pulsed=true;
                V.X+=Dir*200;
                if(!Resolved && Old.Owner<0 && !Old.Stun && !Old.Freeze) {
                    Start(V,Stagger,12); V.Stun=12; V.Owner=I; Cue(V,Shove);
                }
                continue;
            }
            bool Throwing=Old.Act==Throw && Old.Age<Moves[Throw].Startup+Moves[Throw].Active;
            if(M==Throw && (Other || Throwing || (Press[J]&Grab))) {
                // A simultaneous throw appears in both contact lists.
                if(Throwing && Old.Age>=Moves[Throw].Startup && (F[J].Contact&(1<<I)) && J<I) continue;
                V.X+=Dir*55; U.X-=Dir*55; Cue(V,Tech); Cue(U,Tech); continue;
            }
            bool Low=Old.Act==LowGuard, Guarding=Low||Old.Act==StandGuard;
            auto D=Moves[M]; bool Ranged=IsRanged(M);
            int Power=I>=2?65:At.Partner?88:100;
            int Damage=D.Damage*Power/100;
            if(Old.Bag&Crown) Damage=Damage*85/100;
            bool Guarded=Guarding && M!=Throw && (Other || ((M!=Cleave||!Low) && (M!=Sweep||Low)));
            if(Other && (Guarded || Old.Owner>=0 || Resolved))
            {
                if(Guarded) {
                    if(!Ranged) U.X-=Dir*50;
                    if(V.Act!=Stagger) Cue(V,Cover);
                }
                else if(!V.Extra && V.HP>0) {
                    V.HP-=Damage*35/100; V.Extra=1; Cue(V,Glance);
                    if(V.HP<=0) Finisher[J]=I;
                }
                continue;
            }
            Resolved=true;
            int Pause=M==Cleave || M==Throw?7:4;
            if(!Ranged) U.Freeze=std::max(U.Freeze,Pause);
            V.Freeze=std::max(V.Freeze,Pause); V.Owner=I; V.Progress=0;
            V.Focus=I; V.Lock=D.HitStun+6; U.Victim=J;
            if(Guarded)
            {
                const bool Plus=M==Jab && (At.Bag&Pommel);
                V.Stun=D.BlockStun+(Plus?3:0);
                int Push=D.Push+(Plus?35:0);
                if(!Ranged) {
                    int Overflow=std::max(0,Push-(Edge-Dir*Old.X));
                    Push-=Overflow;
                    U.X-=Dir*(Overflow+((Old.Bag&Bell)?65:0));
                }
                V.X+=Dir*Push; Cue(V,Block);
            }
            else
            {
                bool Countered=Old.Attacking() && Old.Age<Moves[Old.Act].Startup;
                bool Punished=Old.Attacking() && Old.Age>=Moves[Old.Act].Startup+Moves[Old.Act].Active;
                if(Countered) Damage=Damage*115/100;
                V.HP-=Damage; V.Meter=std::min(100,V.Meter+11);
                if(V.HP<=0) Finisher[J]=I;
                U.Combo=Old.Owner==I && Old.Act==Stagger?U.Combo+1:1;
                Start(V,Stagger,D.HitStun+(Countered?4:0)); V.Stun=V.Duration;
                V.X+=Dir*(D.Push+(M==Jab?3:12)); Cue(V,Countered?Counter:Punished?Punish:Hit);
            }
        }
    }
    for(int I=0;I<Count;++I)
    {
        Unit& U=F[I]; if(U.Status!=Playing || !Snap[I].Alive()) continue;
        U.X=std::clamp(U.X,-Edge,Edge);
        if(U.HP<=0)
        {
            if(U.Reserve>0) {
                U.HP=U.Reserve; U.Reserve=0; U.Partner=3-U.Partner; U.Stun=0; U.Inv=38;
                Start(U,Swap,21); U.Age=12; Cue(U,Change);
            }
            else {
                if(Finisher[I]>=0) ++F[Finisher[I]].Kills;
                U.HP=0; U.Status=Dead; Start(U,Knockout,45); Drop(I);
            }
            continue;
        }
        if(I<2)
        {
            if(U.Act==Channel && (Keys[I]&Use) && AtGate(I)) ++U.Progress; else U.Progress=0;
            if(U.Progress>=ExitTicks) { U.Status=Escaped; Vault[I]|=U.Bag; ++Score[I]; }
            else if(Frame>=EndTime) { U.Status=Timeout; Drop(I); }
        }
        for(int J=0;J<I;++J)
        {
            Unit& V=F[J];
            if(!V.Alive() || U.Lane!=V.Lane || U.Z+V.Z>90) continue;
            int Gap=U.X-V.X, Overlap=73-std::abs(Gap);
            if(Overlap>0) {
                int D=Sign(Gap); U.X=std::clamp(U.X+D*((Overlap+1)/2),-Edge,Edge);
                V.X=std::clamp(V.X-D*(Overlap/2),-Edge,Edge);
            }
        }
    }
}
}
