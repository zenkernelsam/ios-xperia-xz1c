// _deoxysii_encrypt @ 0x1003ae628
__int64 __fastcall deoxysii_encrypt(
        __int64 a1,
        _QWORD *a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8)
{
  __int64 result; // x0
  _BYTE v16[272]; // [xsp+8h] [xbp-168h] BYREF
  __int128 v17; // [xsp+118h] [xbp-58h] BYREF

  result = 0xFFFFFFFFLL;
  if ( a1 && a3 && a7 && a8 )
  {
    sub_1003AE734(v16, a8);
    sub_1003AE7F0(&v17, v16, a7, a5, a6, a3, a4);
    sub_1003AE8D8(a1, a3, a4, v16, a7, &v17);
    *(_OWORD *)(a1 + a4) = v17;
    if ( a2 )
      *a2 = a4 + 16;
    sodium_memzero((__int64)v16, 0x110u);
    sodium_memzero((__int64)&v17, 0x10u);
    return 0;
  }
  return result;
}
