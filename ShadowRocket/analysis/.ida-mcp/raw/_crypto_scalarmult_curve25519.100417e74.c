// _crypto_scalarmult_curve25519 @ 0x100417e74
__int64 __fastcall crypto_scalarmult_curve25519(__int64 a1)
{
  __int64 i; // x8
  unsigned __int8 v4; // [xsp+Fh] [xbp-11h]

  v4 = 0;
  if ( (unsigned int)crypto_scalarmult_curve25519_ref10_implementation() )
    return 0xFFFFFFFFLL;
  for ( i = 0; i != 32; ++i )
    v4 |= *(_BYTE *)(a1 + i);
  return (unsigned int)(((v4 << 23) - 0x800000) >> 31);
}
