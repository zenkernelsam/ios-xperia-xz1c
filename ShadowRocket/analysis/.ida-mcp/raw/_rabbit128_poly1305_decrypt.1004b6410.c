// _rabbit128_poly1305_decrypt @ 0x1004b6410
__int64 __fastcall rabbit128_poly1305_decrypt(
        __int64 a1,
        unsigned __int64 *a2,
        __int64 a3,
        unsigned __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8)
{
  __int64 result; // x0
  unsigned __int64 v10; // x20
  char v15[16]; // [xsp+8h] [xbp-48h] BYREF

  result = 0xFFFFFFFFLL;
  v10 = a4 - 16;
  if ( a4 >= 0x10 && a1 && a3 && a7 && a8 && v10 <= 0x3FFFFFFFD0LL )
  {
    sub_1004B62B8(v15, a5, a6, a3, v10, a8, a7);
    if ( (unsigned int)sodium_memcmp(v15, (char *)(a3 + v10), 16) )
    {
      sodium_memzero((__int64)v15, 0x10u);
      return 0xFFFFFFFFLL;
    }
    else
    {
      sub_1004B60CC(a1, a3, v10, a8, a7);
      sodium_memzero((__int64)v15, 0x10u);
      result = 0;
      if ( a2 )
        *a2 = v10;
    }
  }
  return result;
}
