// _crypto_box_curve25519xchacha20poly1305_beforenm @ 0x100411af0
__int64 crypto_box_curve25519xchacha20poly1305_beforenm(int *a1, __int64 a2, __int64 a3, __int64 a4, ...)
{
  __int64 v5; // x4
  __int64 v6; // x5
  __int64 v7; // x6
  __int64 v8; // x7
  __int64 v10; // [xsp+0h] [xbp-40h]
  __int64 v11[4]; // [xsp+8h] [xbp-38h] BYREF

  if ( (unsigned int)crypto_scalarmult_curve25519((__int64)v11) )
    return 0xFFFFFFFFLL;
  else
    return crypto_core_hchacha20(a1, dword_10065B320, (int *)v11, 0, v5, v6, v7, v8, v10, v11[0], v11[1], v11[2]);
}
