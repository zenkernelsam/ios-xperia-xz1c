// _blake2b_init @ 0x1004115a8
__int64 __fastcall blake2b_init(
        _OWORD *a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8)
{
  __int64 v8; // x8
  char v10; // [xsp+8h] [xbp-48h]
  __int16 v11; // [xsp+9h] [xbp-47h]
  char v12; // [xsp+Bh] [xbp-45h]
  __int128 v13; // [xsp+Ch] [xbp-44h]
  __int128 v14; // [xsp+1Ch] [xbp-34h]
  _BYTE v15[28]; // [xsp+2Ch] [xbp-24h] BYREF

  if ( (unsigned int)(a2 - 65) <= 0xFFFFFFBF )
    sodium_misuse((__int64)a1, a2, a3, a4, a5, a6, a7, a8);
  v8 = 0;
  v10 = a2;
  v11 = 256;
  v12 = 1;
  v13 = 0u;
  v14 = 0u;
  memset(v15, 0, sizeof(v15));
  *a1 = xmmword_10065B2E0;
  a1[1] = xmmword_10065B2F0;
  a1[2] = xmmword_10065B300;
  a1[3] = xmmword_10065B310;
  a1[4] = 0u;
  a1[5] = 0u;
  a1[6] = 0u;
  a1[7] = 0u;
  a1[8] = 0u;
  a1[9] = 0u;
  a1[10] = 0u;
  a1[11] = 0u;
  a1[12] = 0u;
  a1[13] = 0u;
  a1[14] = 0u;
  a1[15] = 0u;
  a1[16] = 0u;
  a1[17] = 0u;
  a1[20] = 0u;
  a1[21] = 0u;
  *(_OWORD *)((char *)a1 + 345) = 0u;
  a1[18] = 0u;
  a1[19] = 0u;
  do
  {
    a1[v8] = veorq_s8((int8x16_t)a1[v8], *(int8x16_t *)(&v10 + v8 * 16));
    ++v8;
  }
  while ( v8 != 4 );
  return 0;
}
