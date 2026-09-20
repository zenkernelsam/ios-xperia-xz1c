// __crypto_sign_ed25519_ref10_hinit @ 0x10041833c
__int64 __fastcall _crypto_sign_ed25519_ref10_hinit(__int64 a1, int a2)
{
  __int64 result; // x0
  __int64 v5; // x3

  result = crypto_hash_sha512_init(a1);
  if ( a2 )
    return crypto_hash_sha512_update(a1, aSiged25519NoEd, 0x22u, v5);
  return result;
}
