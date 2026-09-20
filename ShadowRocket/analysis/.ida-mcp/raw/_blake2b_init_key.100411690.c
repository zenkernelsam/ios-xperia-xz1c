// _blake2b_init_key @ 0x100411690
__int64 __fastcall blake2b_init_key(
        _OWORD *a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8)
{
  __int64 v9; // x8
  _OWORD v11[8]; // [xsp+0h] [xbp-E0h] BYREF
  _BYTE v12[2]; // [xsp+88h] [xbp-58h]
  __int16 v13; // [xsp+8Ah] [xbp-56h]
  __int128 v14; // [xsp+8Ch] [xbp-54h]
  __int128 v15; // [xsp+9Ch] [xbp-44h]
  _BYTE v16[28]; // [xsp+ACh] [xbp-34h] BYREF

  if ( (unsigned int)(a2 - 65) <= 0xFFFFFFBF || !a3 || (unsigned int)(a4 - 65) <= 0xFFFFFFBF )
    sodium_misuse((__int64)a1, a2, a3, a4, a5, a6, a7, a8);
  v9 = 0;
  v12[0] = a2;
  v13 = 257;
  v14 = 0u;
  v15 = 0u;
  memset(v16, 0, sizeof(v16));
  v12[1] = a4;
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
    a1[v9] = veorq_s8((int8x16_t)a1[v9], *(int8x16_t *)&v12[v9 * 16]);
    ++v9;
  }
  while ( v9 != 4 );
  memset(v11, 0, sizeof(v11));
  __memcpy_chk(v11, a3, (unsigned int)a4, 128);
  blake2b_update(a1, v11, 128);
  sodium_memzero((__int64)v11, 0x80u);
  return 0;
}
