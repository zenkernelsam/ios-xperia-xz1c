// _blake3_hasher_init_keyed @ 0x1002474a4
double __fastcall blake3_hasher_init_keyed(__int64 a1, __int128 *a2)
{
  __int128 v2; // q0
  __int128 v3; // q1

  v2 = *a2;
  v3 = a2[1];
  *(_OWORD *)a1 = *a2;
  *(_OWORD *)(a1 + 16) = v3;
  *(_OWORD *)(a1 + 32) = v2;
  *(_OWORD *)(a1 + 48) = v3;
  *(_QWORD *)(a1 + 64) = 0;
  *(_OWORD *)(a1 + 72) = 0u;
  *(_OWORD *)(a1 + 88) = 0u;
  *(_OWORD *)(a1 + 104) = 0u;
  *(_OWORD *)(a1 + 120) = 0u;
  *(_WORD *)(a1 + 136) = 0;
  *(_BYTE *)(a1 + 138) = 16;
  *(_BYTE *)(a1 + 144) = 0;
  return 0.0;
}
