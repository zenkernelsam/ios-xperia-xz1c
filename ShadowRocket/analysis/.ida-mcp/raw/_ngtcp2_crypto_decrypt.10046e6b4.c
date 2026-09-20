// _ngtcp2_crypto_decrypt @ 0x10046e6b4
__int64 __fastcall ngtcp2_crypto_decrypt(
        __int64 a1,
        _QWORD *a2,
        __int64 *a3,
        __int64 a4,
        unsigned __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9)
{
  __int64 v15; // x25
  unsigned __int64 v16; // x0
  _BYTE v18[8]; // [xsp+18h] [xbp-48h] BYREF

  v15 = *a3;
  v16 = sub_100265370(*a2);
  if ( a5 < v16 )
    return 0xFFFFFFFFLL;
  if ( (unsigned int)sub_100265AC8(v15, a1, v18, a5 - v16, a6, a7, a4, a5, a8, a9) == 1 )
    return 0;
  return 0xFFFFFFFFLL;
}
