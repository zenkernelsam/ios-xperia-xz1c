// _blake2b_long @ 0x1004113bc
__int64 __fastcall blake2b_long(
        _OWORD *a1,
        unsigned __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8)
{
  __int64 v8; // x21
  int v9; // w20
  __int64 v11; // x0
  __int128 v12; // q1
  _OWORD *v13; // x19
  unsigned int v14; // w20
  __int128 v15; // q1
  __int64 v17; // [xsp+0h] [xbp-2B0h]
  __int128 v18; // [xsp+40h] [xbp-270h] BYREF
  __int128 v19; // [xsp+50h] [xbp-260h]
  __int128 v20; // [xsp+60h] [xbp-250h]
  __int128 v21; // [xsp+70h] [xbp-240h]
  __int128 __src; // [xsp+80h] [xbp-230h] BYREF
  __int128 v23; // [xsp+90h] [xbp-220h]
  __int128 v24; // [xsp+A0h] [xbp-210h]
  __int128 v25; // [xsp+B0h] [xbp-200h]
  _BYTE v26[440]; // [xsp+C0h] [xbp-1F0h] BYREF

  if ( HIDWORD(a2) )
  {
    v8 = 0xFFFFFFFFLL;
    goto LABEL_18;
  }
  v9 = a2;
  if ( a2 <= 0x40 )
  {
    v11 = crypto_generichash_blake2b_init((__int64)v26, 0, 0, a2, a5, a6, a7, a8, v17);
    if ( (v11 & 0x80000000) == 0 )
    {
      v11 = crypto_generichash_blake2b_update();
      if ( (v11 & 0x80000000) == 0 )
      {
        v11 = crypto_generichash_blake2b_update();
        if ( (v11 & 0x80000000) == 0 )
          v11 = crypto_generichash_blake2b_final((__int64)v26, (__int64)a1, v9);
      }
    }
    goto LABEL_17;
  }
  v11 = crypto_generichash_blake2b_init((__int64)v26, 0, 0, 64, a5, a6, a7, a8, v17);
  if ( (v11 & 0x80000000) != 0
    || (v11 = crypto_generichash_blake2b_update(), (v11 & 0x80000000) != 0)
    || (v11 = crypto_generichash_blake2b_update(), (v11 & 0x80000000) != 0)
    || (v11 = crypto_generichash_blake2b_final((__int64)v26, (__int64)&__src, 0x40u), (v11 & 0x80000000) != 0) )
  {
LABEL_17:
    v8 = v11;
    goto LABEL_18;
  }
  v12 = v23;
  *a1 = __src;
  a1[1] = v12;
  v13 = a1 + 2;
  v14 = v9 - 32;
  if ( v14 >= 0x41 )
  {
    do
    {
      v18 = __src;
      v19 = v23;
      v20 = v24;
      v21 = v25;
      v11 = crypto_generichash_blake2b((__int64)&__src, 64, (__int64)&v18, 64, 0, 0);
      if ( (v11 & 0x80000000) != 0 )
        goto LABEL_17;
      v15 = v23;
      *v13 = __src;
      v13[1] = v15;
      v13 += 2;
      v14 -= 32;
    }
    while ( v14 > 0x40 );
  }
  v18 = __src;
  v19 = v23;
  v20 = v24;
  v21 = v25;
  v8 = crypto_generichash_blake2b((__int64)&__src, v14, (__int64)&v18, 64, 0, 0);
  if ( (v8 & 0x80000000) == 0 )
    memcpy(v13, &__src, v14);
LABEL_18:
  sodium_memzero((__int64)v26, 0x180u);
  return v8;
}
