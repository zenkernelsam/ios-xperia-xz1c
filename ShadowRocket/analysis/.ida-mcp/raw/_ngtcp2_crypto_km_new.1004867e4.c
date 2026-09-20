// _ngtcp2_crypto_km_new @ 0x1004867e4
__int64 __fastcall ngtcp2_crypto_km_new(
        void ***a1,
        const void *a2,
        size_t a3,
        void **a4,
        const void *a5,
        size_t a6,
        __int64 a7)
{
  __int64 v13; // x21

  v13 = ngtcp2_crypto_km_nocopy_new(a1, a3, a6, a7);
  if ( !(_DWORD)v13 )
  {
    if ( a3 )
      memcpy(**a1, a2, a3);
    if ( a4 )
      (*a1)[2] = *a4;
    memcpy((*a1)[3], a5, a6);
  }
  return v13;
}
