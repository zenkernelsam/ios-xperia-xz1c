// _deoxysii_decrypt @ 0x1003aea58
__int64 __fastcall deoxysii_decrypt(
        __int64 a1,
        rsize_t *a2,
        __int64 a3,
        unsigned __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8)
{
  __int64 v8; // x20
  rsize_t v9; // x21
  _BYTE v17[272]; // [xsp+8h] [xbp-178h] BYREF
  char v18[16]; // [xsp+118h] [xbp-68h] BYREF

  v8 = 0xFFFFFFFFLL;
  v9 = a4 - 16;
  if ( a4 >= 0x10 && a1 && a3 && a7 && a8 )
  {
    sub_1003AE734(v17, a8);
    sub_1003AE8D8(a1, a3, v9, v17, a7, a3 + v9);
    sub_1003AE7F0(v18, v17, a7, a5, a6, a1, v9);
    if ( (unsigned int)sodium_memcmp(v18, (char *)(a3 + v9), 16) )
    {
      sodium_memzero(a1, v9);
    }
    else
    {
      v8 = 0;
      if ( a2 )
        *a2 = v9;
    }
    sodium_memzero((__int64)v17, 0x110u);
    sodium_memzero((__int64)v18, 0x10u);
  }
  return v8;
}
