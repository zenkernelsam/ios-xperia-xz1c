// _crypto_box_curve25519xsalsa20poly1305_keypair @ 0x100411bd0
__int64 __fastcall crypto_box_curve25519xsalsa20poly1305_keypair(__int64 a1, __int64 a2)
{
  randombytes_buf(a2, 32);
  return crypto_scalarmult_curve25519_base();
}
