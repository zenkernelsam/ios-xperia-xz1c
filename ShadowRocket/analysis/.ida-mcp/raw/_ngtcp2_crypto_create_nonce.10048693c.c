// _ngtcp2_crypto_create_nonce @ 0x10048693c
void *__fastcall ngtcp2_crypto_create_nonce(char *a1, const void *a2, size_t a3, unsigned __int64 a4)
{
  void *result; // x0

  if ( a3 <= 7 )
    sub_10052A5A8();
  result = memcpy(a1, a2, a3);
  *(_QWORD *)&a1[a3 - 8] ^= bswap64(a4);
  return result;
}
