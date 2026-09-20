// _rabbit128_poly1305_encrypt @ 0x1004b6018
__int64 __fastcall rabbit128_poly1305_encrypt(
        __int64 a1,
        _QWORD *a2,
        __int64 a3,
        unsigned __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8)
{
  __int64 result; // x0

  if ( a4 > 0x3FFFFFFFC0LL || a1 == 0 || a3 == 0 || a7 == 0 || a8 == 0 )
    return 0xFFFFFFFFLL;
  sub_1004B60CC(a1, a3, a4, a8, a7);
  sub_1004B62B8(a1 + a4, a5, a6, a1, a4, a8, a7);
  result = 0;
  if ( a2 )
    *a2 = a4 + 16;
  return result;
}
