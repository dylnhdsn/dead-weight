#pragma once

class UTexture2D;

// Shared, full-resolution sRGB atlases. Call on the game thread.
// The spell sheet uses straight alpha. UI sprites keep their authored alpha.
UTexture2D* DWSpellSheet();
UTexture2D* DWArtwork(const TCHAR* File);
