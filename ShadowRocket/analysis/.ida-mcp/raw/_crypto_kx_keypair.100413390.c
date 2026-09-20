// _crypto_kx_keypair @ 0x100413390
__int64 __fastcall crypto_kx_keypair(__int64 a1, __int64 a2)
{
  randombytes_buf(a2, 32);
  return crypto_scalarmult_base(a1, a2);
}
