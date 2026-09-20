// _crypto_box_curve25519xsalsa20poly1305_beforenm @ 0x100411c04
__int64 crypto_box_curve25519xsalsa20poly1305_beforenm(int *a1, __int64 a2, __int64 a3, __int64 a4, ...)
{
  __int64 v5; // x4
  __int64 v6; // x5
  __int64 v7; // x6
  __int64 v8; // x7
  __int64 v10; // [xsp+0h] [xbp-40h]
  int v11[8]; // [xsp+8h] [xbp-38h] BYREF

  if ( (unsigned int)crypto_scalarmult_curve25519((__int64)v11) )
    return 0xFFFFFFFFLL;
  else
    return crypto_core_hsalsa20(a1, dword_10065B330, v11, 0, v5, v6, v7, v8, v10);
}
