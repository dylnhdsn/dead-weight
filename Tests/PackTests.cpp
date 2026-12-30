// Compile this file on its own with the Source/DeadWeight include directory.
#include "DWPack.h"
#include <cstdio>
#include <cstdlib>

namespace
{
using DW::Pack;
constexpr int All = (1 << Pack::Slots) - 1;

#define CHECK(expr) do { if (!(expr)) { \
    std::fprintf(stderr, "%s:%d  %s\n", __FILE__, __LINE__, #expr); \
    std::exit(1); \
} } while (false)

void FirstFit()
{
    Pack P;
    P.Sync(All);
    const int Width[] = {1, 2, 1, 3, 2}, Height[] = {3, 2, 4, 3, 2};
    const int Col[] = {0, 1, 3, 4, 1}, Row[] = {0, 0, 0, 0, 2};
    for (int I = 0; I < Pack::Slots; ++I)
    {
        CHECK(P.W(I) == Width[I] && P.H(I) == Height[I]);
        CHECK(P.X[I] == Col[I] && P.Y[I] == Row[I] && !P.Rotated[I]);
    }
    CHECK(P.At(6, 2, All) == 3);
    CHECK(P.At(7, 2, All) == -1);
    CHECK(P.At(6, 2, All & ~(1 << 3)) == -1);
}

void RotationAndCollision()
{
    Pack P;
    constexpr int Gear = (1 << 0) | (1 << 2);
    CHECK(P.Place(0, 2, 2, false, Gear));
    CHECK(P.Place(2, 4, 1, false, Gear));
    CHECK(!P.Fits(0, 2, 2, true, Gear));
    CHECK(!P.Place(0, 2, 2, true, Gear));
    CHECK(P.X[0] == 2 && P.Y[0] == 2 && !P.Rotated[0]);
    CHECK(P.At(2, 4, Gear) == 0 && P.At(4, 2, Gear) == 2);
    CHECK(P.Place(2, 4, 1, true, Gear));
    CHECK(P.W(2) == 4 && P.H(2) == 1 && P.At(7, 1, Gear) == 2);
    CHECK(P.Place(0, 2, 2, true, Gear));
    CHECK(P.At(2, 4, Gear) == -1 && P.At(4, 2, Gear) == 0);
    P.Sync(All);
    CHECK(P.Rotated[0] && P.X[0] == 2 && P.Y[0] == 2);
    CHECK(P.Rotated[2] && P.X[2] == 4 && P.Y[2] == 1);
}

void Bounds()
{
    Pack P;
    CHECK(!P.Place(-1, 0, 0, false, All));
    CHECK(!P.Place(Pack::Slots, 0, 0, false, All));
    CHECK(!P.Place(2, -1, 2, false, All));
    CHECK(!P.Place(2, 3, -1, false, All));
    CHECK(!P.Place(2, 7, 3, false, All));
    CHECK(!P.Place(2, 5, 5, true, All));
    CHECK(P.At(-1, 0, All) == -1 && P.At(0, -1, All) == -1);
    CHECK(P.At(8, 0, All) == -1 && P.At(0, 6, All) == -1);
    CHECK(P.Place(2, 7, 2, false, All));
    CHECK(P.Place(2, 4, 5, true, All));
    CHECK(P.At(7, 5, All) == 2);
}

void Fragmentation()
{
    // The earliest blade position would block the shield. Try another blade
    // position before disturbing the already arranged quiver and seal.
    Pack Manual;
    CHECK(Manual.Place(0, 0, 0, false, All));
    CHECK(Manual.Place(1, 4, 2, false, All));
    Manual.Sync(All);
    CHECK(Manual.X[0] == 0 && Manual.Y[0] == 0);
    CHECK(Manual.X[1] == 4 && Manual.Y[1] == 2);
    for (int I = 0; I < Pack::Slots; ++I)
        CHECK(Manual.Fits(I, Manual.X[I], Manual.Y[I], Manual.Rotated[I], All));

    Pack P;
    constexpr int Gear = (1 << 0) | (1 << 2) | (1 << 3);
    CHECK(P.Place(0, 5, 2, false, Gear));
    CHECK(P.Place(2, 2, 1, false, Gear));
    for (int Row = 0; Row < Pack::Rows; ++Row)
        for (int Col = 0; Col < Pack::Cols; ++Col)
            CHECK(!P.Fits(3, Col, Row, false, Gear));
    P.Sync(Gear);
    CHECK(P.At(P.X[3], P.Y[3], Gear) == 3);
    CHECK(P.At(P.X[0], P.Y[0], Gear) == 0);
    CHECK(P.At(P.X[2], P.Y[2], Gear) == 2);
    CHECK((P.X[0] == 5 && P.Y[0] == 2) || (P.X[2] == 2 && P.Y[2] == 1));
}

void MaskTransitions()
{
    for (int Before = 0; Before <= All; ++Before)
        for (int After = 0; After <= All; ++After)
        {
            Pack P;
            P.Sync(Before);
            P.Sync(After);
            int Cells[Pack::Slots] = {};
            for (int Row = 0; Row < Pack::Rows; ++Row)
                for (int Col = 0; Col < Pack::Cols; ++Col)
                {
                    const int Slot = P.At(Col, Row, After);
                    if (Slot >= 0) ++Cells[Slot];
                }
            const Pack Saved = P;
            P.Sync(After);
            for (int I = 0; I < Pack::Slots; ++I)
            {
                CHECK(P.X[I] == Saved.X[I] && P.Y[I] == Saved.Y[I] && P.Rotated[I] == Saved.Rotated[I]);
                if (After & (1 << I))
                {
                    CHECK(Cells[I] == P.W(I) * P.H(I));
                    CHECK(P.Fits(I, P.X[I], P.Y[I], P.Rotated[I], After));
                }
                else CHECK(Cells[I] == 0 && P.X[I] == -1 && P.Y[I] == -1 && !P.Rotated[I]);
            }
        }
}
}

int main()
{
    FirstFit();
    RotationAndCollision();
    Bounds();
    Fragmentation();
    MaskTransitions();
    std::puts("PASS  pack placement, rotation, collision, bounds, fragmentation and all 1,024 mask transitions");
    return 0;
}
