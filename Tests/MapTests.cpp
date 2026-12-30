// Standalone C++20 map and pack integration tests. Link only with DWSim.cpp.
#include "DWSim.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <vector>

namespace
{
using namespace DW;
constexpr int Clearance = 72;
constexpr int AllGear = Quarrel | Seal | Pommel | Bell | Crown;
constexpr int WallCount = sizeof(WallX) / sizeof(WallX[0]);
#define CHECK(expr) do { if (!(expr)) { \
    std::fprintf(stderr, "%s:%d  %s\n", __FILE__, __LINE__, #expr); \
    throw std::runtime_error("check failed"); \
} } while (false)

bool Clear(int X, int Lane)
{
    if (std::abs(X) > Edge || Lane < 0 || Lane > 2) return false;
    for (int I = 0; I < WallCount; ++I)
        if (WallLane[I] == Lane && std::abs(X - WallX[I]) < Clearance) return false;
    return true;
}

void Place(Unit& U, int X, int Lane)
{
    U.X = X;
    U.From = U.Dest = U.Lane = Lane;
}

Raid Map(bool TwoPlayers = false)
{
    Raid R{};
    R.Reset();
    R.Humans = 3;
    for (int I = TwoPlayers ? 2 : 1; I < Count; ++I) R.F[I] = {};
    return R;
}

void Advance(Raid& R, int Ticks, int A = 0, int B = 0)
{
    for (int I = 0; I < Ticks; ++I) R.Step(A, B);
}

void WorldLayout()
{
    Raid R{};
    R.Reset();
    static_assert(Edge == 14000 && ExitX == 13300 && WallCount == 6);
    CHECK(Clear(-ExitX, 0) && Clear(ExitX, 2));
    int Npcs = 0;
    for (int I = 0; I < Count; ++I)
    {
        const auto& U = R.F[I];
        if (I >= 2 && U.Alive()) ++Npcs;
        CHECK(Clear(U.X, U.Lane));
    }
    CHECK(Npcs == 24);
    int Gear = 0, Filled = 0;
    for (const auto& C : R.Chests)
    {
        if (!C.Items) continue;
        CHECK(Clear(C.X, C.Lane));
        Gear |= C.Items;
        ++Filled;
    }
    CHECK(Gear == AllGear && Filled == 34);
    for (int I = 0; I < WallCount; ++I)
    {
        CHECK(WallLane[I] >= 0 && WallLane[I] < 3);
        CHECK(std::abs(WallX[I]) < Edge - Clearance);
    }
}

// Reference route on the 7 cm walk lattice. This plans using map data alone.
// Every leg then runs through actual input, movement, and 18-frame lane changes.
void Travel(Raid& R, int GoalX, int GoalLane)
{
    constexpr int Walk = 7;
    constexpr int Columns = 2 * Edge / Walk + 1;
    const auto& U = R.F[0];
    const int Start = U.Lane * Columns + (U.X + Edge) / Walk;
    std::vector<int> Parent(3 * Columns, -1), Queue{Start};
    Parent[Start] = Start;
    int Goal = -1;
    for (size_t I = 0; I < Queue.size(); ++I)
    {
        const int Node = Queue[I];
        const int Lane = Node / Columns, Col = Node % Columns;
        const int X = Col * Walk - Edge;
        if (Lane == GoalLane && std::abs(GoalX - X) <= Walk / 2)
        {
            Goal = Node;
            break;
        }
        for (int D : {-1, 1, -Columns, Columns})
        {
            const int Next = Node + D;
            if ((D == 1 && Col == Columns - 1) || (D == -1 && Col == 0)) continue;
            if (Next < 0 || Next >= 3 * Columns || Parent[Next] != -1) continue;
            if (!Clear((Next % Columns) * Walk - Edge, Next / Columns)) continue;
            Queue.push_back(Next);
            Parent[Next] = Node;
        }
    }
    CHECK(Goal >= 0);
    std::vector<int> Route;
    for (int N = Goal; N != Start; N = Parent[N]) Route.push_back(N);
    for (auto It = Route.rbegin(); It != Route.rend(); ++It)
    {
        const int Node = *It, D = Node - Parent[Node];
        if (std::abs(D) == 1) R.Step(D > 0 ? Right : Left);
        else
        {
            R.Step(D > 0 ? Far : Near);
            CHECK(U.Act == Shift);
            Advance(R, 17);
        }
        CHECK(U.Alive());
        CHECK(U.X == (Node % Columns) * Walk - Edge && U.Lane == Node / Columns);
    }
}

void TraverseAndExtract()
{
    auto R = Map();
    auto& U = R.F[0];
    Place(U, -Edge, 1);
    R.Step(Left);
    CHECK(U.X == -Edge);
    std::vector<int> Targets;
    for (int I = 0; I < Caches; ++I) if (R.Chests[I].Items) Targets.push_back(I);
    std::sort(Targets.begin(), Targets.end(), [&](int A, int B) {
        return R.Chests[A].X < R.Chests[B].X;
    });
    for (int I : Targets)
    {
        const Cache C = R.Chests[I];
        Travel(R, C.X, C.Lane);
        CHECK(R.CacheAt(0) == I);
        R.Step(Use);
        CHECK(R.Chests[I].Items == 0);
        CHECK(((U.Bag | U.Stowed) & C.Items) == C.Items);
        R.Step(0);
    }
    Travel(R, Edge, 1);
    R.Step(Right);
    CHECK(U.X == Edge && (U.Bag | U.Stowed) == AllGear);
    Travel(R, -Edge, 1);
    // Remain deployed well past the original three-minute cutoff.
    Advance(R, 60 * 181);
    CHECK(U.Alive() && R.Vault[0] == 0);
    for (int Side : {-1, 1})
    {
        auto Trip = R;
        Travel(Trip, Side * ExitX, Side < 0 ? 0 : 2);
        CHECK(Trip.AtGate(0));
        Advance(Trip, ExitTicks, Use);
        CHECK(Trip.F[0].Status == Escaped && Trip.Vault[0] == AllGear);
        CHECK(Trip.Score[0] == 1 && Trip.Score[1] == 0);
    }
}

void BarrierMovement()
{
    for (int I = 0; I < WallCount; ++I)
    {
        const int X = WallX[I], Lane = WallLane[I];
        for (int D : {-1, 1})
        {
            auto R = Map();
            auto& U = R.F[0];
            Place(U, X - D * 100, Lane);
            const int Walk = D > 0 ? Right : Left;
            Advance(R, 40, Walk);
            CHECK(U.X == X - D * Clearance);
            R.Step(Walk | Jump);
            Advance(R, 42, Walk);
            CHECK(U.X == X - D * Clearance);
            Advance(R, 10, D > 0 ? Left : Right);
            CHECK(U.X == X - D * (Clearance + 70));
        }
        for (int From : {Lane - 1, Lane + 1})
        {
            if (!Clear(X, From)) continue;
            for (int Offset : {1 - Clearance, 0, Clearance - 1, Clearance + 1})
            {
                auto R = Map();
                Place(R.F[0], X + Offset, From);
                R.Step(From < Lane ? Far : Near);
                Advance(R, 20);
                CHECK(R.F[0].Lane == (std::abs(Offset) < Clearance ? From : Lane));
                CHECK(R.F[0].X == X + Offset);
            }
        }
    }
}

void BarrierCombat()
{
    for (int I = 0; I < WallCount; ++I)
    for (int D : {-1, 1})
    {
        const int X = WallX[I], Lane = WallLane[I];
        for (int Attack : {Heavy, Shoot, Cast})
        {
            auto R = Map(true);
            Place(R.F[0], X - D * Clearance, Lane);
            Place(R.F[1], X + D * Clearance, Lane);
            R.F[0].Face = D;
            R.F[0].Bag = Quarrel | Seal;
            R.Step(Attack);
            CHECK(R.F[0].Act == (Attack == Heavy ? Cleave : Attack == Shoot ? Bolt : Pillar));
            Advance(R, Attack == Cast ? 62 : 29);
            CHECK(!R.Shots[0].Life);
            CHECK(R.F[1].HP == R.F[1].MaxHP && R.F[1].X == X + D * Clearance);
            // The same setup on one side of the wall must still connect.
            auto Control = Map(true);
            Place(Control.F[0], X - D * 3 * Clearance, Lane);
            Place(Control.F[1], X - D * Clearance, Lane);
            Control.F[0].Face = D;
            Control.F[0].Bag = Quarrel | Seal;
            Control.Step(Attack);
            Advance(Control, Attack == Cast ? 62 : 29);
            CHECK(Control.F[1].HP < Control.F[1].MaxHP);
            CHECK(Control.F[1].X == X - D * Clearance);
        }
        // Displacement exceeds the clearance. It must not tunnel through the wall.
        auto R = Map(true);
        Place(R.F[0], X - D * 180, Lane);
        Place(R.F[1], X - D * 90, Lane);
        R.Step(Grab);
        Advance(R, Moves[Throw].Startup - 1);
        CHECK(R.F[1].HP < R.F[1].MaxHP && R.F[1].X == X - D * Clearance);
    }
}

void WearAndStow()
{
    auto R = Map(true);
    CHECK(!R.Wear(-1, 0, true) && !R.Wear(2, 0, true));
    CHECK(!R.Wear(0, -1, false) && !R.Wear(0, 5, false));
    for (int I : {0, 1})
    {
        auto& U = R.F[I];
        CHECK(!R.Wear(I, 0, true));
        U.Bag = AllGear;
        for (int K = 0; K < 5; ++K)
        {
            CHECK(R.Wear(I, K, false));
            CHECK((U.Stowed & (1 << K)) && !(U.Bag & (1 << K)));
            CHECK((U.Bag | U.Stowed) == AllGear && !(U.Bag & U.Stowed));
        }
        CHECK(U.Bag == 0);
    }
    R.Step(Shoot, Cast);
    CHECK(!R.F[0].Attacking() && !R.F[1].Attacking());
    R.Step(0);
    CHECK(R.Wear(0, 0, true) && R.Wear(1, 1, true));
    CHECK(R.F[0].Bag == Quarrel && R.F[1].Bag == Seal);
    R.Step(Shoot, Cast);
    CHECK(R.F[0].Act == Bolt && R.F[1].Act == Pillar);
    CHECK(!R.Wear(0, 0, false) && !R.Wear(1, 1, false));
    CHECK(!R.Wear(0, 4, true) && !R.Wear(1, 4, true));
    auto Fresh = Map();
    Fresh.F[0].Bag = Crown;
    Fresh.F[0].Freeze = 1;
    CHECK(!Fresh.Wear(0, 4, false));
    Fresh.F[0].Freeze = 0;
    Fresh.F[0].Stun = 1;
    CHECK(!Fresh.Wear(0, 4, false));
    Fresh.Step(0);
    CHECK(Fresh.Wear(0, 4, false));

    auto Equipment = Map(true);
    Place(Equipment.F[0], 0, 1);
    Place(Equipment.F[1], 90, 1);
    Equipment.F[0].Bag = Crown;
    auto Packed = Equipment;
    CHECK(Packed.Wear(0, 4, false));
    Advance(Equipment, Moves[Jab].Startup, 0, Light);
    Advance(Packed, Moves[Jab].Startup, 0, Light);
    CHECK(Packed.F[0].HP == Packed.F[0].MaxHP - Moves[Jab].Damage);
    CHECK(Equipment.F[0].HP > Packed.F[0].HP);
}

void PackOnExtractionAndDeath()
{
    for (int I : {0, 1})
    {
        auto R = Map(true);
        auto& U = R.F[I];
        U.Bag = Crown | Pommel | Bell;
        CHECK(R.Wear(I, 4, false));
        R.Vault[I] = Quarrel;
        auto Escape = R;
        Place(Escape.F[I], ExitX, 2);
        Advance(Escape, ExitTicks, I ? 0 : Use, I ? Use : 0);
        CHECK(Escape.F[I].Status == Escaped);
        CHECK(Escape.Vault[I] == (Quarrel | Crown | Pommel | Bell));
        CHECK(!Escape.Wear(I, 4, true));

        Place(U, 0, 1);
        Place(R.F[1-I], 80, 1);
        U.HP = 1;
        R.Step(I ? Light : 0, I ? 0 : Light);
        Advance(R, 30);
        CHECK(U.Status == Dead && !U.Bag && !U.Stowed);
        CHECK(R.Vault[I] == Quarrel && !R.Wear(I, 4, true));
        const int Drop = R.CacheAt(1-I);
        CHECK(Drop >= 0 && R.Chests[Drop].Items == (Crown | Pommel | Bell));
        R.Step(I ? Use : 0, I ? 0 : Use);
        CHECK(!R.Chests[Drop].Items && R.F[1-I].Bag == (Crown | Pommel | Bell));
        R.Reset();
        CHECK(!R.F[I].Stowed && !R.F[1-I].Bag && R.Vault[I] == Quarrel);
    }
}

void RivalDetour()
{
    auto Pursue = [](int StartX, int TargetX, int Lane, int Limit)
    {
        auto R = Map(true);
        R.Humans = 1;
        Place(R.F[0], TargetX, Lane);
        Place(R.F[1], StartX, Lane);
        for (int Tick = 0; Tick < Limit && R.F[0].HP == R.F[0].MaxHP; ++Tick)
        {
            R.Step(0);
            CHECK(Clear(R.F[1].X, R.F[1].Lane));
        }
        if (R.F[0].HP == R.F[0].MaxHP)
            std::fprintf(stderr, "Rival stalled at x=%d lane=%d while chasing from %d to %d\n",
                R.F[1].X, R.F[1].Lane, StartX, TargetX);
        CHECK(R.F[0].HP < R.F[0].MaxHP);
    };
    for (int D : {-1, 1})
    {
        for (int I = 0; I < WallCount; ++I)
            Pursue(WallX[I] - D * 150, WallX[I] + D * 150, WallLane[I], 480);
        // No single lane is clear from end to end.
        Pursue(-D * ExitX, D * ExitX, 1, 7500);
    }
}
}

int main()
{
    const struct Case { const char* Name; void (*Run)(); } Cases[] = {
        {"six lane walls, 24 NPCs, valid caches and two gates", WorldLayout},
        {"walk the full map, loot every cache, survive overtime and take both exits", TraverseAndExtract},
        {"run, jump and change lanes at each side of each wall", BarrierMovement},
        {"walls intercept melee, bolts, magic and throw displacement", BarrierCombat},
        {"equip, stow and lock gear during attacks or hitstop", WearAndStow},
        {"extract or drop both equipped and stowed loot in either seat", PackOnExtractionAndDeath},
        {"rival detours around lane walls from either direction", RivalDetour}
    };
    int Failed = 0;
    for (const auto& T : Cases)
    {
        try { T.Run(); std::printf("PASS  %s\n", T.Name); }
        catch (const std::exception& E)
        {
            ++Failed;
            std::fprintf(stderr, "FAIL  %s (%s)\n", T.Name, E.what());
        }
    }
    return Failed ? 1 : 0;
}
