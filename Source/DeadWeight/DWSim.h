#pragma once

// Data in centimetres and fixed 60 Hz frames. Engine-free to allow headless CI and replay.
namespace DW
{
enum Key : int {
    Left=1, Right=2, Far=4, Near=8, Down=16, Guard=32, Jump=64, Light=128,
    Heavy=256, Shoot=512, Cast=1024, Grab=2048, Break=4096, Use=8192,
    Switch=16384, Tag=32768, Restart=65536, Pair=131072, Feint=262144
};
enum Move : int { Still, Jab, Cleave, Sweep, Bolt, Pillar, Throw, StandGuard, LowGuard,
    Stagger, Knockout, Air, Shift, Burst, Duck, Channel, Swap };
enum Item : int { Quarrel=1, Seal=2, Pommel=4, Bell=8, Crown=16 };
enum Result : int { Playing, Escaped, Dead };
enum Feedback : int { None, Hit, Block, Cover, Counter, Tech, Loot, Shove, Punish, Glance, Change, Cancelled };
constexpr int CancelCost=45;
constexpr int Count=26, Caches=48, ExitX=13300, ExitTicks=90, Edge=14000;
inline constexpr int WallX[]={10000,6000,2000,-2000,-6000,-10000};
inline constexpr int WallLane[]={1,2,0,2,1,0};
inline constexpr int WallBuffer=72;
bool Open(int X,int Lane);
bool Separated(int X,int Target,int Lane);
struct Data { int Startup, Active, Recovery, Damage, HitStun, BlockStun, Reach, Push;
    constexpr int Length() const { return Startup-1+Active+Recovery; }
};
inline constexpr Data Moves[] = {
    {}, {5,3,9,65,15,10,120,10}, {22,4,21,158,30,15,185,42}, {10,3,17,95,22,12,156,25},
    {15,1,24,86,19,13,0,32}, {21,1,28,147,25,18,0,48}, {7,2,26,172,32,0,96,136}
};
struct Unit
{
    int X=0, Lane=1, Face=1, Style=0, HP=0, MaxHP=0, Act=0, Age=0, Duration=0;
    int Focus=-1, Bag=0, Stowed=0, Meter=100, Freeze=0, Stun=0, Contact=0, Mark=0, Flash=0, ImpactMove=Still;
    int Dest=1, From=1, Z=0, Walking=0, Progress=0, Status=Playing, Kills=0;
    int Reserve=0, Partner=0, Cool=0, Combo=0, Chain=0, LastItem=0, Victim=-1;
    int Prev=0, Queue=0, TTL=0, Lock=0, Owner=-1, Extra=0, Inv=0, Think=0, Origin=0, Mana=0;
    int LastDI=0, Starter=Still, Confirmed=0; // World direction, victim's first hit, current strike result.
    bool Alive() const { return HP>0 && Status==Playing; }
    bool Attacking() const { return Act>=Jab && Act<=Throw; }
};
struct Cache { int X=0, Lane=0, Items=0; };
struct Shot { int X=0, Lane=0, DX=0, Life=0, Touched=0; };
struct Raid
{
    Unit F[Count];
    Cache Chests[Caches];
    Shot Shots[Count];
    int Frame=0, Humans=1, Vault[2]={}, Score[2]={};
    void Reset(bool Training=false);
    void Step(int A, int B=0);
    int Enemy(int Id, int Direction=0, bool Across=false) const;
    int AI(int Id) const;
    int CacheAt(int Id) const;
    bool AtGate(int Id) const;
    void Drop(int Id);
    bool Wear(int Id,int Slot,bool Equip);
};
}
