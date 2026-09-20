// _crypto_hash_sha512_update @ 0x100416418
__int64 crypto_hash_sha512_update(__int64 a1, char *a2, unsigned __int64 a3, __int64 a4, ...)
{
  char *v4; // x21
  unsigned __int64 v6; // x9
  __int64 v7; // x8
  __int64 v8; // x24
  unsigned __int64 v9; // x22
  _BYTE *v10; // x8
  char v11; // t1
  _BYTE *v12; // x19
  char *v13; // x9
  char v14; // t1
  char *v15; // x21
  char v16; // t1
  _BYTE v18[640]; // [xsp+8h] [xbp-308h] BYREF
  _BYTE v19[64]; // [xsp+288h] [xbp-88h] BYREF

  if ( a3 )
  {
    v4 = a2;
    __dmb(9u);
    v6 = *(_QWORD *)(a1 + 72);
    v7 = (v6 >> 3) & 0x7F;
    *(_QWORD *)(a1 + 64) += __CFADD__(v6, 8 * a3) + (a3 >> 61);
    *(_QWORD *)(a1 + 72) = v6 + 8 * a3;
    v8 = 128 - v7;
    v9 = a3 - (128 - v7);
    if ( a3 >= 128 - v7 )
    {
      v12 = (_BYTE *)(a1 + 80);
      v13 = a2;
      do
      {
        v14 = *v13++;
        *(_BYTE *)(a1 + v7++ + 80) = v14;
      }
      while ( v7 != 128 );
      sub_10041655C(a1, a1 + 80, v18, v19);
      v15 = &v4[v8];
      if ( v9 >= 0x80 )
      {
        do
        {
          sub_10041655C(a1, v15, v18, v19);
          v15 += 128;
          v9 -= 128LL;
        }
        while ( v9 > 0x7F );
      }
      for ( ; v9; --v9 )
      {
        v16 = *v15++;
        *v12++ = v16;
      }
      sodium_memzero(v18, 0x2C0u);
    }
    else
    {
      v10 = (_BYTE *)(v7 + a1 + 80);
      do
      {
        v11 = *v4++;
        *v10++ = v11;
        --a3;
      }
      while ( a3 );
    }
  }
  return 0;
}
