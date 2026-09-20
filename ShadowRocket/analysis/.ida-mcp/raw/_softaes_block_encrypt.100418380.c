// _softaes_block_encrypt @ 0x100418380
unsigned __int64 __fastcall softaes_block_encrypt(
        unsigned __int64 a1,
        unsigned __int64 a2,
        __int64 a3,
        double a4,
        double a5,
        double a6,
        int8x16_t a7,
        int8x16_t a8)
{
  __int64 v8; // x8
  int8x8_t v9; // d0
  int8x8_t v10; // d2
  __int64 *v11; // x9
  __int64 v12; // x12
  __int64 *v13; // x13
  __int64 i; // x14
  int8x16_t v16; // [xsp+0h] [xbp-470h] BYREF
  _BYTE v17[128]; // [xsp+40h] [xbp-430h] BYREF
  __int64 v18; // [xsp+C0h] [xbp-3B0h] BYREF
  int8x16x2_t v19; // 0:kr00_32.32

  v8 = 0;
  v9.i8[0] = a1;
  v9.i8[1] = BYTE4(a1);
  v9.i8[2] = a2;
  v9.i8[3] = BYTE4(a2);
  v9.i8[4] = BYTE5(a1);
  v9.i8[5] = BYTE1(a2);
  v9.i8[6] = BYTE5(a2);
  v9.i8[7] = BYTE1(a1);
  v10.i8[0] = BYTE2(a2);
  v10.i8[1] = BYTE6(a2);
  v10.i8[2] = BYTE2(a1);
  v10.i8[3] = BYTE6(a1);
  v10.i8[4] = HIBYTE(a2);
  v10.i8[5] = BYTE3(a1);
  v10.i8[6] = HIBYTE(a1);
  *(int8x8_t *)a7.i8 = vand_s8(v9, (int8x8_t)0xF0F0F0F0F0F0F0FLL);
  v10.i8[7] = BYTE3(a2);
  *(int8x8_t *)a8.i8 = vand_s8(v10, (int8x8_t)0xF0F0F0F0F0F0F0FLL);
  v19.val[0] = a7;
  v19.val[1] = a8;
  v16 = vqtbl2q_s8(v19, (int8x16_t)xmmword_100663470);
  v11 = &v18;
  do
  {
    v12 = 16 * v8;
    v13 = v11;
    for ( i = 3; i != 19; i += 4 )
    {
      *((_DWORD *)v13 - 32) = dword_1007FEE98[v12 | v16.u8[i - 3]];
      *((_DWORD *)v13 - 16) = dword_1007FEE98[v12 | v16.u8[i - 2]];
      *(_DWORD *)v13 = dword_1007FEE98[v12 | v16.u8[i - 1]];
      *((_DWORD *)v13 + 16) = dword_1007FEE98[v12 | v16.u8[i]];
      v13 += 32;
    }
    ++v8;
    v11 = (__int64 *)((char *)v11 + 4);
  }
  while ( v8 != 16 );
  return ((unsigned int)(*(_DWORD *)((unsigned __int64)v17 & 0xFFFFFFFFFFFFFFC3LL | (4LL * ((unsigned __int8)a1 >> 4)))
                       ^ __ROR4__(
                           *(_DWORD *)(((unsigned __int64)v17 & 0xFFFFFFFFFFFFFFC3LL | (4 * ((a1 >> 44) & 0xF))) + 0x40),
                           24))
        ^ __ROR4__(*(_DWORD *)(((unsigned __int64)v17 & 0xFFFFFFFFFFFFFFC3LL | (4 * ((a2 >> 20) & 0xF))) + 0x80), 16)
        ^ __ROR4__(*(_DWORD *)(((unsigned __int64)v17 | (4 * (a2 >> 60))) + 0xC0), 8)
        | ((unsigned __int64)((unsigned int)(*(_DWORD *)(((unsigned __int64)v17 & 0xFFFFFFFFFFFFFFC3LL
                                                        | (4 * ((a1 >> 36) & 0xF)))
                                                       + 0x100)
                                           ^ __ROR4__(
                                               *(_DWORD *)(((unsigned __int64)v17 & 0xFFFFFFFFFFFFFFC3LL
                                                          | (4LL * ((unsigned __int16)a2 >> 12)))
                                                         + 0x140),
                                               24))
                            ^ __ROR4__(
                                *(_DWORD *)(((unsigned __int64)v17 & 0xFFFFFFFFFFFFFFC3LL | (4 * ((a2 >> 52) & 0xF)))
                                          + 0x180),
                                16)
                            ^ __ROR4__(
                                *(_DWORD *)(((unsigned __int64)v17 & 0xFFFFFFFFFFFFFFC3LL
                                           | (4LL * ((unsigned int)a1 >> 28)))
                                          + 0x1C0),
                                8)) << 32))
       ^ a3;
}
