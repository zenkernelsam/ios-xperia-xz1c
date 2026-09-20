// _blake3_hasher_init @ 0x100247468
double __fastcall blake3_hasher_init(__int64 a1)
{
  *(_OWORD *)a1 = xmmword_1005CAA28;
  *(_OWORD *)(a1 + 16) = xmmword_1005CAA38;
  *(_OWORD *)(a1 + 32) = xmmword_1005CAA28;
  *(_OWORD *)(a1 + 48) = xmmword_1005CAA38;
  *(_QWORD *)(a1 + 64) = 0;
  *(_OWORD *)(a1 + 72) = 0u;
  *(_OWORD *)(a1 + 88) = 0u;
  *(_OWORD *)(a1 + 104) = 0u;
  *(_OWORD *)(a1 + 120) = 0u;
  *(_WORD *)(a1 + 136) = 0;
  *(_BYTE *)(a1 + 138) = 0;
  *(_BYTE *)(a1 + 144) = 0;
  return 0.0;
}
