#pragma once

// Inventory positions are local to the grid. The item mask remains authoritative.
namespace DW
{
struct Pack
{
    static constexpr int Cols = 8, Rows = 6, Slots = 5;
    int X[Slots] = {-1, -1, -1, -1, -1};
    int Y[Slots] = {-1, -1, -1, -1, -1};
    bool Rotated[Slots] = {};

    int W(int Slot) const { return Valid(Slot) ? Size[Slot][Rotated[Slot]] : 0; }
    int H(int Slot) const { return Valid(Slot) ? Size[Slot][!Rotated[Slot]] : 0; }

    int At(int Col, int Row, int Mask) const
    {
        if (Col < 0 || Row < 0 || Col >= Cols || Row >= Rows) return -1;
        for (int I = 0; I < Slots; ++I)
        {
            if (!(Mask & (1 << I)) || X[I] < 0 || Y[I] < 0) continue;
            if (Col >= X[I] && Row >= Y[I] && Col - X[I] < W(I) && Row - Y[I] < H(I))
                return I;
        }
        return -1;
    }

    bool Fits(int Slot, int Col, int Row, bool Turned, int Mask) const
    {
        if (!Valid(Slot) || Col < 0 || Row < 0) return false;
        const int Width = Size[Slot][Turned], Height = Size[Slot][!Turned];
        if (Col > Cols - Width || Row > Rows - Height) return false;
        // A drag or turn may overlap the item's old footprint.
        const int Others = Mask & ~(1 << Slot);
        for (int J = Row; J < Row + Height; ++J)
            for (int I = Col; I < Col + Width; ++I)
                if (At(I, J, Others) >= 0) return false;
        return true;
    }

    bool Place(int Slot, int Col, int Row, bool Turned, int Mask)
    {
        if (!Fits(Slot, Col, Row, Turned, Mask)) return false;
        X[Slot] = Col;
        Y[Slot] = Row;
        Rotated[Slot] = Turned;
        return true;
    }

    void Sync(int Mask)
    {
        int Kept = 0;
        for (int I = 0; I < Slots; ++I)
        {
            if ((Mask & (1 << I)) && Fits(I, X[I], Y[I], Rotated[I], Kept))
                Kept |= 1 << I;
            else
            {
                X[I] = Y[I] = -1;
                Rotated[I] = false;
            }
        }
        if (Fill(Mask, Kept)) return;

        // Fragmentation can block a shield even with many free cells. Try moving
        // a single old item before compacting. Every subset fits from an empty grid.
        for (int I = 0; I < Slots; ++I)
            if ((Kept & (1 << I)) && Fill(Mask, Kept & ~(1 << I))) return;
        Fill(Mask, 0);
    }

private:
    // Quiver, seal, blade, shield, crown, in bit order.
    static constexpr int Size[Slots][2] = {{1, 3}, {2, 2}, {1, 4}, {3, 3}, {2, 2}};
    static bool Valid(int Slot) { return Slot >= 0 && Slot < Slots; }

    bool Fill(int Mask, int Placed)
    {
        for (int I = 0; I < Slots; ++I)
        {
            const int Bit = 1 << I;
            if (!(Mask & Bit) || (Placed & Bit)) continue;
            // When several items arrive together, keep the first fit that
            // leaves space for the rest. Search depth is at most five items.
            Pack Trial = *this;
            const int Turns = Size[I][0] == Size[I][1] ? 1 : 2;
            for (int Turn = 0; Turn < Turns; ++Turn)
                for (int Row = 0; Row < Rows; ++Row)
                    for (int Col = 0; Col < Cols; ++Col)
                        if (Trial.Place(I, Col, Row, Turn != 0, Placed) && Trial.Fill(Mask, Placed | Bit))
                        {
                            *this = Trial;
                            return true;
                        }
            return false;
        }
        return true;
    }
};
}
