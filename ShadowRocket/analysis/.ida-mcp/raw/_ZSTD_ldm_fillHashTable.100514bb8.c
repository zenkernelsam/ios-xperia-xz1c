// _ZSTD_ldm_fillHashTable @ 0x100514bb8
__int64 __fastcall ZSTD_ldm_fillHashTable(__int64 result, unsigned __int64 a2, unsigned __int64 a3, _DWORD *a4)
{
  int v4; // w8
  int v5; // w9
  int v6; // w10
  unsigned __int64 v7; // x23
  unsigned int v8; // w11
  unsigned int v9; // w12
  __int64 v10; // x13
  char v11; // w10
  unsigned __int64 v12; // x21
  __int64 v13; // x22
  unsigned __int64 v14; // x25
  __int64 v15; // x20
  __int64 v16; // x19
  __int64 *v17; // x28
  __int64 v18; // t1
  __int64 v19; // x8
  int v20; // w27
  char v21; // w11
  __int64 v22; // x10
  unsigned __int8 v23; // w12
  unsigned __int64 v24; // [xsp+0h] [xbp-90h]
  __int64 *v25; // [xsp+8h] [xbp-88h]
  __int64 v26; // [xsp+10h] [xbp-80h]
  __int64 v27; // [xsp+18h] [xbp-78h]
  unsigned int v29; // [xsp+2Ch] [xbp-64h] BYREF
  _QWORD v30[2]; // [xsp+30h] [xbp-60h] BYREF

  v5 = a4[1];
  v4 = a4[2];
  v27 = *(_QWORD *)(result + 8);
  v7 = (unsigned int)a4[3];
  v6 = a4[4];
  if ( (unsigned int)v7 >= 0x40 )
    v8 = 64;
  else
    v8 = a4[3];
  v9 = v6 - 1;
  v10 = ~(-1LL << v6);
  v11 = v8 - v6;
  if ( v9 >= v8 )
    v11 = 0;
  v30[0] = 0xFFFFFFFFLL;
  v30[1] = v10 << v11;
  if ( a2 < a3 )
  {
    v12 = a2;
    v13 = result;
    v24 = a3;
    v25 = (__int64 *)(result + 64);
    v14 = a2 + (unsigned int)v7;
    v15 = (unsigned int)~(-1 << (v5 - v4));
    do
    {
      v29 = 0;
      result = sub_100514D24(v30, v12, a3 - v12, v25, &v29);
      v26 = result;
      v16 = v29;
      if ( v29 )
      {
        v17 = v25;
        do
        {
          v18 = *v17++;
          v19 = v12 + v18;
          if ( v12 + v18 >= v14 )
          {
            v20 = v19 - v7;
            result = ZSTD_XXH64((_QWORD *)(v19 - (unsigned int)v7), v7, 0);
            v21 = a4[2];
            v22 = *(_QWORD *)(v13 + 56);
            v23 = *(_BYTE *)(v22 + (result & v15));
            *(_QWORD *)(*(_QWORD *)(v13 + 40) + 8 * ((result & v15) << v21) + 8LL * v23) = result & 0xFFFFFFFF00000000LL
                                                                                         | (unsigned int)(v20 - v27);
            *(_BYTE *)(v22 + (result & v15)) = (v23 + 1) & ~(-1 << v21);
          }
          --v16;
        }
        while ( v16 );
      }
      v12 += v26;
      a3 = v24;
    }
    while ( v12 < v24 );
  }
  return result;
}
