// _crypto_box_keypair @ 0x100413324
// attributes: thunk
__int64 __fastcall crypto_box_keypair(__int64 a1, __int64 a2)
{
  return crypto_box_curve25519xsalsa20poly1305_keypair(a1, a2);
}
