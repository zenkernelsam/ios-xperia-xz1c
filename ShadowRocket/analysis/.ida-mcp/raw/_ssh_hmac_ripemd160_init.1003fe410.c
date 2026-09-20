// _ssh_hmac_ripemd160_init @ 0x1003fe410
_DWORD *__fastcall ssh_hmac_ripemd160_init(
        __int64 a1,
        unsigned __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        __int64 a10,
        __int64 a11,
        __int64 a12,
        __int64 a13,
        __int64 a14,
        __int64 a15,
        __int64 a16,
        __int128 a17,
        __int128 a18,
        __int128 a19,
        __int128 a20)
{
  _DWORD *v22; // x19
  unsigned __int64 v23; // x8
  int8x16_t v24; // q0
  int8x16_t v25; // q1
  int8x16_t v26; // q2
  _BYTE v28[64]; // [xsp+0h] [xbp-B0h] BYREF
  _OWORD v29[4]; // [xsp+40h] [xbp-70h] BYREF

  v22 = calloc(1u, 0xB0u);
  if ( v22 )
  {
    memset(v29, 0, sizeof(v29));
    if ( a2 < 0x41 )
    {
      if ( a1 && a2 )
        __memcpy_chk(v29, a1, a2, 64);
    }
    else
    {
      sub_1003920FC(a1, a2, v29);
    }
    v23 = 0;
    v24.i64[0] = 0x3636363636363636LL;
    v24.i64[1] = 0x3636363636363636LL;
    v25.i64[0] = 0x5C5C5C5C5C5C5C5CLL;
    v25.i64[1] = 0x5C5C5C5C5C5C5C5CLL;
    do
    {
      v26 = (int8x16_t)v29[v23 / 4];
      *(int8x16_t *)&v28[v23 * 4] = veorq_s8(v26, v24);
      *(int8x16_t *)&v22[v23 + 27] = veorq_s8(v26, v25);
      v23 += 4LL;
    }
    while ( v23 != 16 );
    v22[2] = 1;
    v22[43] = 20;
    sub_10038DDE8(v22 + 3);
    sub_100391C04(v22 + 3, v28, 64);
  }
  return v22;
}
