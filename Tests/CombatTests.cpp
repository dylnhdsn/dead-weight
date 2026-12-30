// Build as a standalone C++20 executable alongside DWSim.cpp. No engine or assets required.
#include "DWSim.h"
#include <cstdio>
#include <initializer_list>
#include <stdexcept>

namespace
{
using namespace DW;

#define CHECK(expr) do { if (!(expr)) { \
    std::fprintf(stderr, "%s:%d  %s\n", __FILE__, __LINE__, #expr); \
    throw std::runtime_error("check failed"); \
} } while (false)

Raid Duel(int Distance = 90)
{
    Raid R{};
    R.Reset();
    R.Humans = 3;
    for (int I = 2; I < Count; ++I) R.F[I] = {};
    for (auto& Chest : R.Chests) Chest = {};
    for (int I = 0; I < 2; ++I)
    {
        auto& F = R.F[I];
        F.X = I * Distance;
        F.From = F.Dest = F.Lane = 1;
        F.Face = I == 0 ? 1 : -1;
        F.Focus = 1 - I;
        CHECK(F.Alive() && F.HP == F.MaxHP);
    }
    return R;
}

void Advance(Raid& R, int Ticks, int A = 0, int B = 0)
{
    for (int I = 0; I < Ticks; ++I) R.Step(A, B);
}

void JabTimingAndReach()
{
    auto R = Duel(120);
    const int HP = R.F[1].HP;
    R.Step(Light);
    Advance(R, 3);
    CHECK(R.F[1].HP == HP);
    R.Step(0);
    CHECK(R.F[1].HP == HP - Moves[Jab].Damage);
    Advance(R, 30);
    CHECK(R.F[1].HP == HP - Moves[Jab].Damage);

    auto Outside = Duel(121);
    Outside.Step(Light);
    Advance(Outside, 24);
    CHECK(Outside.F[1].HP == HP);
}

// Probe actual input acceptance on independent copies. Counting animation ticks alone
// can hide asymmetric hitstop or an off-by-one when stun expires.
int FirstFreeTick(Raid R, int Id)
{
    for (int Tick = 1; Tick <= 60; ++Tick)
    {
        Raid Probe = R;
        Probe.Step(Id == 0 ? Far : 0, Id == 1 ? Far : 0);
        if (Probe.F[Id].Act == Shift) return Tick;
        R.Step(0);
    }
    throw std::runtime_error("fighter never became actionable");
}

void BlockAdvantage()
{
    for (int Item : {0, int(Pommel)})
    {
        auto R = Duel();
        R.F[0].Bag = Item;
        R.Step(Light, Guard);
        Advance(R, 4, 0, Guard);
        CHECK(R.F[1].HP == R.F[1].MaxHP);
        CHECK(R.F[1].Stun > 0);
        const int Advantage = FirstFreeTick(R, 1) - FirstFreeTick(R, 0);
        CHECK(Advantage == (Item ? 2 : -1));
    }
}

void GuardReadsAndThrows()
{
    const auto Connects = [](int Attack, int Defense)
    {
        auto R = Duel(84);
        R.Step(Attack, Defense);
        Advance(R, 24, 0, Defense);
        return R.F[1].HP < R.F[1].MaxHP;
    };
    CHECK(!Connects(Light, Guard));
    CHECK(!Connects(Light, Guard | Down));
    CHECK(!Connects(Heavy, Guard));
    CHECK(Connects(Heavy, Guard | Down));
    CHECK(Connects(Light | Down, Guard));
    CHECK(!Connects(Light | Down, Guard | Down));
    CHECK(Connects(Grab, Guard));
    CHECK(Connects(Grab, Guard | Down));
}

void ShieldPushback()
{
    const auto Separation = [](int Gear)
    {
        auto R = Duel();
        R.F[1].Bag = Gear;
        R.Step(Light, Guard);
        Advance(R, 24, 0, Guard);
        CHECK(R.F[1].HP == R.F[1].MaxHP);
        return R.F[1].X - R.F[0].X;
    };
    CHECK(Separation(Bell) > Separation(0));

    auto Wall = Duel();
    Wall.F[1].X = Edge;
    Wall.F[0].X = Edge - 90;
    Wall.F[0].Bag = Pommel;
    Wall.Step(Light, Guard);
    Advance(Wall, 4, 0, Guard);
    CHECK(Wall.F[1].X == Edge);
    CHECK(Wall.F[1].X - Wall.F[0].X == 135);
}

void SimultaneousTrade()
{
    auto R = Duel();
    R.Step(Light, Light);
    Advance(R, 4);
    CHECK(R.F[0].HP < R.F[0].MaxHP);
    CHECK(R.F[1].HP < R.F[1].MaxHP);
    CHECK(R.F[0].MaxHP - R.F[0].HP == R.F[1].MaxHP - R.F[1].HP);

    auto Lethal = Duel();
    Lethal.F[0].HP = Lethal.F[1].HP = 1;
    Lethal.Step(Light, Light);
    Advance(Lethal, 4);
    for (int Id = 0; Id < 2; ++Id)
    {
        CHECK(Lethal.F[Id].Status == Dead);
        CHECK(Lethal.F[Id].Kills == 1);
    }
}

void ContactCancel()
{
    for (int Range : {90, 170})
    {
        auto R = Duel(Range);
        R.Step(Light);
        Advance(R, 4);
        R.Step(Heavy);
        Advance(R, 4);
        CHECK(R.F[0].Act == (Range == 90 ? Cleave : Jab));
    }
}

void DirectionalInfluence()
{
    for (int Facing : {-1, 1})
    for (int Direction : {-1, 0, 1})
    {
        // Compensate for the defender's 7 cm walk on the contact tick.
        auto R = Duel(Facing * 90 - Direction * 7);
        R.Step(Light);
        Advance(R, 3);
        R.Step(0, Direction > 0 ? Right : Direction < 0 ? Left : 0);
        CHECK(R.F[1].LastDI == Direction);
        const int After = Facing * 103 + Direction * 8;
        CHECK(R.F[1].X == After);
        Advance(R, 6, 0, Direction > 0 ? Left : Right);
        CHECK(R.F[1].X == After);
        CHECK(R.F[1].LastDI == Direction);
    }
    auto Wall = Duel();
    Wall.F[1].X = Edge;
    Wall.F[0].X = Edge - 90;
    Wall.Step(Light);
    Advance(Wall, 3);
    Wall.Step(0, Right);
    CHECK(Wall.F[1].X == Edge);
    CHECK(Wall.F[0].X == Edge - 98);
}

void PaidCancel()
{
    auto R = Duel();
    R.Step(Heavy);
    Advance(R, 21);
    CHECK(R.F[0].Freeze == 7);
    R.Step(Feint | Guard);
    Advance(R, 6, Guard);
    CHECK(R.F[0].Act == Cleave && R.F[0].Meter == 100);
    R.Step(Guard);
    CHECK(R.F[0].Act == StandGuard);
    CHECK(R.F[0].Meter == 100 - CancelCost && R.F[0].Mark == Cancelled);
    auto Blocked = Duel();
    Blocked.Step(Light, Guard);
    Advance(Blocked, 4, 0, Guard);
    Blocked.Step(Feint | Heavy);
    Advance(Blocked, 4);
    CHECK(Blocked.F[0].Act == Jab && Blocked.F[0].Meter == 100);

    auto Miss = Duel(150);
    Miss.F[0].Bag = Quarrel;
    Miss.Step(Light);
    Advance(Miss, 6);
    for (int Command : {int(Feint), Feint | Guard, Feint | Shoot, Feint | Jump})
    {
        auto Invalid = Miss;
        Invalid.Step(Command);
        CHECK(Invalid.F[0].Act == Jab && Invalid.F[0].Meter == 100);
    }
    auto Broke = Miss;
    Broke.F[0].Meter = CancelCost - 1;
    Broke.Step(Feint | Heavy);
    CHECK(Broke.F[0].Act == Jab && Broke.F[0].Meter == CancelCost - 1);
    Miss.Step(Feint | Heavy);
    CHECK(Miss.F[0].Act == Cleave && Miss.F[0].Meter == 100 - CancelCost);
    CHECK(Miss.F[0].Mark == Cancelled);
}

void ComboProration()
{
    for (int First : {int(Jab), int(Sweep), int(Cleave)})
    {
        auto R = Duel(73);
        R.Step(First == Cleave ? Heavy : First == Sweep ? Down | Light : int(Light));
        Advance(R, Moves[First].Startup - 1);
        const int HP = R.F[1].HP;
        Advance(R, R.F[0].Freeze);
        // A cleave leaves 127 cm of separation. Step in for the jab.
        if (First == Cleave)
        {
            R.Step(Feint | Right);
            R.Step(Light);
        }
        else R.Step(Feint | Light);
        const int Distance = R.F[1].X - R.F[0].X;
        Advance(R, 4);
        CHECK(R.F[1].Chain == 2 && R.F[1].Starter == First);
        CHECK(R.F[1].HP == HP - (First == Jab ? 48 : First == Sweep ? 55 : 61));
        CHECK(R.F[1].X - R.F[0].X == Distance + (First == Jab ? 29 : First == Sweep ? 25 : 21));
        if (First == Jab)
        {
            R.Step(Feint | Light);
            Advance(R, 7);
            R.Step(0, Right);
            CHECK(R.F[1].Chain == 3 && R.F[1].HP == HP - 48 - 42);
            CHECK(R.F[1].X == 115 + 45 + 24);
        }
        Advance(R, 55);
        CHECK(R.F[1].Chain == 0 && R.F[1].Starter == Still);
    }
}

void QuarrelSpacing()
{
    for (int Range : {90, 91})
    {
        auto R = Duel(Range);
        R.F[0].Bag = Quarrel;
        R.Step(Light);
        Advance(R, 4);
        R.Step(Shoot);
        Advance(R, 18);
        CHECK(R.Frame == 24);
        CHECK(R.F[1].HP == R.F[1].MaxHP - 65 - (Range == 90 ? 64 : 0));
        if (Range == 91)
        {
            R.Step(0, Guard);
            CHECK(R.F[1].Mark == Block);
        }
    }
}

void SwitchGuardDuringStun()
{
    auto R = Duel();
    R.F[0].Bag = Seal;
    R.Step(Cast, Guard | Down);
    Advance(R, 48, 0, Guard | Down);
    R.Step(Heavy, Guard | Down);
    R.Step(0, Guard | Down);
    CHECK(R.Frame == 51 && R.F[1].Mark == Block && R.F[1].Stun == 18);
    auto Wrong = R;
    Advance(R, 20, 0, Guard);
    Advance(Wrong, 20, 0, Guard | Down);
    CHECK(R.F[1].HP == R.F[1].MaxHP && R.F[1].Mark == Block);
    CHECK(Wrong.F[1].HP < Wrong.F[1].MaxHP);
}

void ThrowProtection()
{
    auto R = Duel();
    R.Step(Grab);
    Advance(R, 5);
    R.F[1].Owner = 0;
    R.F[1].Stun = 1;
    R.F[1].Act = StandGuard;
    R.Step(0, Guard);
    CHECK(R.F[1].HP == R.F[1].MaxHP);
    auto JumpOut = R;
    JumpOut.Step(0, Jump);
    CHECK(JumpOut.F[1].HP == JumpOut.F[1].MaxHP);
    R.Step(0, Guard);
    CHECK(R.F[1].HP == R.F[1].MaxHP - Moves[Throw].Damage);
}

void FrameKill()
{
    auto Direct = Duel(140);
    Direct.Step(Heavy, Jump);
    Advance(Direct, 39);
    CHECK(Direct.F[1].HP == Direct.F[1].MaxHP);
    auto Timed = Duel(140);
    Timed.Step(Light, Jump);
    Advance(Timed, 15);
    Timed.Step(Heavy);
    Advance(Timed, 20);
    CHECK(Timed.Frame == 37 && Timed.F[1].HP == Timed.F[1].MaxHP);
    Timed.Step(0);
    CHECK(Timed.F[1].HP == Timed.F[1].MaxHP - Moves[Cleave].Damage);
}

void SharedReaction()
{
    auto R = Duel();
    R.Step(0, Light);
    Advance(R, 3);
    auto Single = R;
    Single.Step(0);
    auto SameCaster = R;
    SameCaster.Shots[1] = {0, 1, 0, 10, 0};
    SameCaster.Step(0);
    CHECK(SameCaster.F[0].HP == Single.F[0].HP - Moves[Pillar].Damage * 35 / 100);
    CHECK(FirstFreeTick(SameCaster, 0) == FirstFreeTick(Single, 0));

    auto& Rear = R.F[2];
    Rear = R.F[1];
    Rear.X = -90;
    Rear.Face = 1;
    Rear.Style = 2;
    R.Step(0);
    const int HP = Single.F[0].HP - Moves[Jab].Damage * 65 / 100 * 35 / 100;
    CHECK(R.F[0].HP == HP);
    CHECK(R.F[0].Owner == 1);
    CHECK(FirstFreeTick(R, 0) == FirstFreeTick(Single, 0));
    R.Shots[2] = {R.F[0].X - 15, 1, 15, 10, 0};
    R.Step(0);
    Single.Step(0);
    CHECK(R.F[0].HP == HP);
    CHECK(FirstFreeTick(R, 0) == FirstFreeTick(Single, 0));
}

void BurstTiming()
{
    auto R = Duel();
    R.Step(0, Light);
    Advance(R, 4);
    const int Release = FirstFreeTick(R, 0);
    const int X = R.F[0].X;
    R.Step(0, Break);
    CHECK(R.F[0].X == X - 200);
    CHECK(FirstFreeTick(R, 0) == Release - 1);
    CHECK(R.F[1].Meter == 40);
    Advance(R, 24, 0, Break);
    CHECK(R.F[0].X == X - 200);
    CHECK(R.F[1].Act != Burst);

    auto Clash = Duel();
    auto& Rear = Clash.F[2];
    Rear = Clash.F[1];
    Rear.X = -90;
    Rear.Face = 1;
    Rear.Act = Burst;
    Rear.Duration = 21;
    Rear.Inv = 16;
    Clash.Step(0, Break);
    CHECK(Clash.F[0].X == -200);
    CHECK(Clash.F[0].Stun == 12);
}

void TwoSidedGuard()
{
    for (int Facing : {-1, 1})
    {
        auto R = Duel(100 * Facing);
        R.F[0].Face = Facing;
        R.F[1].Face = -Facing;
        R.Step(Guard, Heavy);
        Advance(R, Moves[Cleave].Startup - 2, Guard);
        // Insert a cultist behind the defender, one tick before its low connects.
        auto& Rear = R.F[2];
        Rear = R.F[1];
        Rear.Style = 2;
        Rear.Face = Facing;
        Rear.X = -100 * Facing;
        Rear.Act = Sweep;
        Rear.Age = Moves[Sweep].Startup - 1;
        Rear.Duration = Moves[Sweep].Length();
        R.F[0].Focus = 1;
        R.F[0].Lock = 20;
        auto Wrong = R;
        R.Step(Guard);
        Wrong.Step(Guard | Down);
        CHECK(R.F[0].HP == R.F[0].MaxHP);
        CHECK(R.F[0].Focus == 1);
        CHECK(R.F[0].Face == Facing);
        CHECK(R.F[0].Mark == Cover || Rear.Mark == Cover);
        CHECK(Wrong.F[0].HP < Wrong.F[0].MaxHP);
        CHECK(Wrong.F[0].Mark != Cover);
    }
}

void RearCoverImpactMove()
{
    auto R = Duel(105);
    auto& Defender = R.F[0];
    R.Step(Guard, Heavy);
    Advance(R, Moves[Cleave].Startup - 1, Guard);
    CHECK(Defender.Mark == Block && Defender.ImpactMove == Cleave);
    const int Stop = Defender.Freeze, Stun = Defender.Stun;
    CHECK(Stop > 0 && Stun > 0);

    // The rear hit during local hitstop needs its own cue without taking over guard.
    auto& Rear = R.F[2];
    Rear.HP = Rear.MaxHP = 300;
    Rear.X = Defender.X - 100;
    Rear.Focus = 0;
    Rear.Act = Sweep;
    Rear.Age = Moves[Sweep].Startup - 1;
    Rear.Duration = Moves[Sweep].Length();
    R.Step(Guard);
    CHECK(Defender.Mark == Cover && Defender.ImpactMove == Sweep);
    CHECK(Defender.Owner == 1 && Defender.Act == StandGuard);
    CHECK(Defender.Stun == Stun && Defender.Freeze == Stop - 1);
    CHECK(Defender.HP == Defender.MaxHP);
    R.Step(Guard);
    CHECK(Defender.Mark == Cover && Defender.ImpactMove == Sweep);
}

void RivalPursuit()
{
    auto R = Duel(700);
    R.Frame = 99;
    R.Humans = 1;
    R.F[0].Lane = 2;
    R.F[1].Lane = 0;
    Advance(R, 240);
    CHECK(R.F[1].Lane == R.F[0].Lane);
    CHECK(R.F[0].HP < R.F[0].MaxHP);
}

void Lanes()
{
    auto R = Duel();
    R.Step(Far);
    CHECK(R.F[0].Act == Shift);
    Advance(R, 17);
    CHECK(R.F[0].Lane == 2);
    R.Step(0, Light);
    Advance(R, 24);
    CHECK(R.F[0].HP == R.F[0].MaxHP);
    R.Step(Far);
    Advance(R, 18);
    CHECK(R.F[0].Lane == 2);
    R.Step(Near);
    Advance(R, 17);
    CHECK(R.F[0].Lane == 1);
}

void TagTiming()
{
    auto R = Duel(600);
    auto& F = R.F[0];
    R.Step(Pair);
    CHECK(F.Partner && F.Reserve > 0);
    CHECK(F.MaxHP < R.F[1].MaxHP);
    F.HP -= 90;
    const int Outgoing = F.HP, Incoming = F.Reserve;
    R.Step(0);
    R.Step(Tag);
    Advance(R, 10);
    CHECK(F.Act == Swap);
    CHECK(F.HP == Outgoing);
    R.Step(0);
    CHECK(F.HP == Incoming);
    CHECK(F.Reserve == Outgoing);
    Advance(R, 11);
    CHECK(F.Act != Swap);
    CHECK(F.Cool > 0);
    R.Step(Tag);
    CHECK(F.Act != Swap);
}

void LootAndTechniques()
{
    for (int Item : {int(Quarrel), int(Seal)})
    {
        const int Button = Item == Quarrel ? Shoot : Cast;
        const int Action = Item == Quarrel ? Bolt : Pillar;
        auto R = Duel(350);
        R.Step(Button);
        CHECK(R.F[0].Act != Action);
        Advance(R, 50);
        R.Chests[0] = {50, 2, Item};
        R.Step(Use);
        CHECK(!(R.F[0].Bag & Item));
        R.Step(0);
        R.Chests[0].Lane = 1;
        R.Step(Use);
        CHECK(R.F[0].Bag & Item);
        CHECK(R.Chests[0].Items == 0);
        CHECK(R.Vault[0] == 0);
        R.Step(0);
        R.Step(Button);
        CHECK(R.F[0].Act == Action);
    }
}

void DodgeRangedAttack()
{
    for (int Button : {int(Shoot), int(Cast)})
    {
        auto R = Duel(350);
        R.F[0].Bag = Quarrel | Seal;
        R.Step(Button);
        Advance(R, 20);
        CHECK(R.Shots[0].Life > 0);
        CHECK(R.F[1].HP == R.F[1].MaxHP);
        auto Dodge = R;
        Dodge.Step(0, Far);
        Advance(Dodge, 42);
        Advance(R, 43);
        CHECK(Dodge.F[1].HP == R.F[1].MaxHP);
        CHECK(R.F[1].HP < R.F[1].MaxHP);
    }
}

void Extraction()
{
    for (int Side : {-1, 1})
    {
        auto R = Duel();
        auto& F = R.F[0];
        F.X = Side * ExitX;
        F.Bag = Quarrel | Pommel;
        CHECK(!R.AtGate(0));
        F.Lane = Side > 0 ? 2 : 0;
        CHECK(R.AtGate(0));
        Advance(R, 89, Use);
        CHECK(F.Status == Playing);
        CHECK(R.Vault[0] == 0);
        R.Step(Use);
        CHECK(F.Status == Escaped);
        CHECK(R.Vault[0] == (Quarrel | Pommel));
        CHECK(R.Vault[1] == 0);
        Advance(R, 60, Use);
        CHECK(F.Status == Escaped);
        CHECK(R.Vault[0] == (Quarrel | Pommel));
    }
}

void InterruptedExtraction()
{
    auto R = Duel();
    R.F[0].X = ExitX;
    R.F[0].Lane = 2;
    R.F[0].Bag = Bell;
    Advance(R, 65, Use);
    CHECK(R.F[0].Progress == 65);
    R.Step(0);
    CHECK(R.F[0].Progress == 0);
    Advance(R, 25, Use);
    CHECK(R.F[0].Status == Playing);
    CHECK(R.Vault[0] == 0);
}

void DefeatDropsLoot()
{
    auto R = Duel();
    R.F[0].HP = 1;
    R.F[0].Bag = Crown;
    R.Step(0, Light);
    Advance(R, 120);
    CHECK(R.F[0].Status == Dead);
    CHECK(!R.F[0].Alive());
    CHECK(R.Vault[0] == 0);
    int Drops = 0;
    for (auto& Chest : R.Chests) if (Chest.Items & Crown) ++Drops;
    CHECK(Drops == 1);
}

void DeathOnExtractionTick()
{
    auto R = Duel();
    R.F[0].HP = 1;
    R.F[0].Bag = Bell;
    R.F[0].Lane = R.F[1].Lane = 2;
    R.F[0].X = ExitX;
    R.F[1].X = ExitX + 90;
    Advance(R, ExitTicks - Moves[Jab].Startup, Use);
    R.Step(Use, Light);
    Advance(R, Moves[Jab].Startup - 2, Use);
    CHECK(R.F[0].Progress == 89 && R.F[0].Status == Playing);
    R.Step(Use);
    CHECK(R.Frame == 90 && R.F[0].Status == Dead);
    CHECK(R.Vault[0] == 0);
    // A kill at the gate must still leave retrievable loot.
    Advance(R, 30);
    R.F[1].X = ExitX;
    R.Step(0, Use);
    CHECK(R.F[1].Bag == Bell);
    CHECK(R.F[1].Progress == 0);
    R.Step(0, Use);
    CHECK(R.F[1].Progress == 1);
}

void LongRaid()
{
    auto R = Duel();
    R.Vault[0] = Pommel;
    R.F[0].Bag = Crown;
    constexpr int TenMinutes = 10 * 60 * 60;
    Advance(R, TenMinutes);
    CHECK(R.Frame == TenMinutes);
    CHECK(R.F[0].Alive() && R.F[1].Alive());
    CHECK(R.F[0].Bag == Crown);
    CHECK(R.Vault[0] == Pommel);
    R.F[0].X = ExitX;
    R.F[0].Lane = 2;
    Advance(R, ExitTicks, Use);
    CHECK(R.F[0].Status == Escaped);
    CHECK(R.Vault[0] == (Pommel | Crown));
    R.Reset();
    CHECK(R.Vault[0] == (Pommel | Crown));
    CHECK(R.F[0].Alive());
}
}

int main()
{
    const struct Case { const char* Name; void (*Run)(); } Cases[] = {
        {"jab timing, reach and single contact", JabTimingAndReach},
        {"pommel changes actual block advantage from -1 to +2", BlockAdvantage},
        {"guard heights and throws", GuardReadsAndThrows},
        {"bell shield increases block separation", ShieldPushback},
        {"simultaneous jabs trade symmetrically", SimultaneousTrade},
        {"buffered cancel requires contact", ContactCancel},
        {"directional influence samples the contact tick in world space", DirectionalInfluence},
        {"paid cancel distinguishes clean hit, block, whiff and meter", PaidCancel},
        {"starter proration, escalating separation and late DI", ComboProration},
        {"jab into bolt is true at 90 cm and blockable at 91 cm", QuarrelSpacing},
        {"guard height remains controllable during pillar blockstun", SwitchGuardDuringStun},
        {"throw vulnerability starts on the first actionable tick", ThrowProtection},
        {"16-tick whiff times a cleave against vertical jump", FrameKill},
        {"secondary hits share one damage allowance and do not reset stun", SharedReaction},
        {"burst displacement and stun limits", BurstTiming},
        {"frontal overhead plus rear low in both directions", TwoSidedGuard},
        {"rear cover identifies the sweep during cleave hitstop", RearCoverImpactMove},
        {"lane timing and isolation", Lanes},
        {"rival crosses two lanes and closes to attack range", RivalPursuit},
        {"pair scaling, tag timing and cooldown", TagTiming},
        {"lane-local loot unlocks ranged and magic actions", LootAndTechniques},
        {"lane change evades a committed bolt or pillar", DodgeRangedAttack},
        {"both gates bank only on tick 90", Extraction},
        {"leaving the channel resets extraction", InterruptedExtraction},
        {"defeat drops one unbanked item and persists", DefeatDropsLoot},
        {"death wins on extraction tick 90 and loot remains reachable", DeathOnExtractionTick},
        {"ten-minute raid keeps carried loot until extraction and preserves the vault", LongRaid}
    };
    int Failed = 0;
    for (auto& T : Cases)
    {
        try
        {
            T.Run();
            std::printf("PASS  %s\n", T.Name);
        }
        catch (const std::exception& Error)
        {
            ++Failed;
            std::fprintf(stderr, "FAIL  %s (%s)\n", T.Name, Error.what());
        }
    }
    return Failed ? 1 : 0;
}
