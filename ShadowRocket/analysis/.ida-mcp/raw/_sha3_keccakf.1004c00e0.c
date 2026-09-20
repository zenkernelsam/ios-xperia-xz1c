// _sha3_keccakf @ 0x1004c00e0
_QWORD *__fastcall sha3_keccakf(_QWORD *result)
{
  __int64 i; // x8
  __int64 j; // x16
  __int64 v3; // x16
  _QWORD *v4; // x17
  __int64 v5; // x1
  __int64 v6; // x1
  __int64 v7; // x2
  __int64 v8; // x1
  unsigned __int64 v9; // x2
  _QWORD *v10; // x3
  __int64 v11; // x16
  __int64 v12; // x17
  __int64 v13; // x1
  __int64 v14; // x2
  __int64 v15; // x16
  _QWORD *v16; // x17
  unsigned __int64 v17; // x1
  _QWORD *v18; // x2
  __int128 v19; // q1
  unsigned __int64 v20; // x2
  __int64 v21; // x2
  int v22; // w3
  _OWORD v23[2]; // [xsp+0h] [xbp-30h]
  __int64 v24; // [xsp+20h] [xbp-10h]

  for ( i = 0; i != 24; ++i )
  {
    for ( j = 0; j != 5; ++j )
      *(_QWORD *)((char *)v23 + j * 8) = result[j + 5] ^ result[j] ^ result[j + 10] ^ result[j + 15] ^ result[j + 20];
    v3 = 0;
    v4 = result;
    do
    {
      v5 = (unsigned int)(v3 - 1);
      if ( !v3 )
        v5 = 4;
      v6 = *((_QWORD *)v23 + v5);
      v7 = (unsigned int)++v3;
      if ( v3 == 5 )
        v7 = 0;
      v8 = v6 ^ __ROR8__(*((_QWORD *)v23 + v7), 63);
      v9 = -5;
      v10 = v4;
      do
      {
        *v10 ^= v8;
        v10 += 5;
        v9 += 5LL;
      }
      while ( v9 < 0x14 );
      ++v4;
    }
    while ( v3 != 5 );
    v11 = 0;
    v12 = result[1];
    do
    {
      v13 = *(int *)((char *)&unk_100673858 + v11);
      v14 = result[v13];
      result[v13] = __ROR8__(v12, -byte_1006737F8[v11]);
      v11 += 4;
      v12 = v14;
    }
    while ( v11 != 96 );
    v15 = 0;
    v16 = result;
    do
    {
      v17 = 0;
      v18 = &result[5 * v15];
      v19 = *((_OWORD *)v18 + 1);
      v23[0] = *(_OWORD *)v18;
      v23[1] = v19;
      v24 = v18[4];
      do
      {
        if ( v17 == 4 )
          v20 = 0;
        else
          v20 = v17 + 1;
        v21 = *((_QWORD *)v23 + v20);
        if ( v17 > 2 )
          v22 = -3;
        else
          v22 = 2;
        v16[v17] ^= *((_QWORD *)v23 + (unsigned int)(v22 + v17)) & ~v21;
        ++v17;
      }
      while ( v17 != 5 );
      ++v15;
      v16 += 5;
    }
    while ( v15 != 5 );
    *result ^= qword_100673738[i];
  }
  return result;
}
