// __crypto_sign_ed25519_verify_detached @ 0x100417020
__int64 __fastcall _crypto_sign_ed25519_verify_detached(char *a1, char *a2, unsigned __int64 a3, char *a4, __int64 a5)
{
  __int64 v11; // x3
  __int64 v12; // x3
  __int64 v13; // x3
  __int64 v14; // x2
  int v15; // w0
  int v16; // w20
  _BYTE v17[120]; // [xsp+0h] [xbp-280h] BYREF
  _BYTE v18[160]; // [xsp+78h] [xbp-208h] BYREF
  char v19[32]; // [xsp+118h] [xbp-168h] BYREF
  _BYTE v20[64]; // [xsp+138h] [xbp-148h] BYREF
  _BYTE v21[208]; // [xsp+178h] [xbp-108h] BYREF

  __dmb(9u);
  if ( !(unsigned int)sc25519_is_canonical(a1 + 32)
    || (unsigned int)ge25519_has_small_order(a1)
    || !(unsigned int)ge25519_is_canonical(a4)
    || (unsigned int)ge25519_has_small_order(a4)
    || (unsigned int)ge25519_frombytes_negate_vartime(v18, a4) )
  {
    return 0xFFFFFFFFLL;
  }
  _crypto_sign_ed25519_ref10_hinit(v21, a5);
  crypto_hash_sha512_update((__int64)v21, a1, 0x20u, v11);
  crypto_hash_sha512_update((__int64)v21, a4, 0x20u, v12);
  crypto_hash_sha512_update((__int64)v21, a2, a3, v13);
  crypto_hash_sha512_final((__int64)v21, (__int64)v20, v14);
  sc25519_reduce(v20);
  ge25519_double_scalarmult_vartime(v17, v20, v18, a1 + 32);
  ge25519_tobytes(v19, v17);
  v15 = crypto_verify_32((__int64)v19, (__int64)a1);
  if ( v19 == a1 )
    v16 = -1;
  else
    v16 = v15;
  return v16 | (unsigned int)sodium_memcmp(a1, v19, 32);
}
