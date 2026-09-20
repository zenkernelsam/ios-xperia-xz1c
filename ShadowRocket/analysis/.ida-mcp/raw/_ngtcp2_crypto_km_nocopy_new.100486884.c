// _ngtcp2_crypto_km_nocopy_new @ 0x100486884
__int64 __fastcall ngtcp2_crypto_km_nocopy_new(__int64 *a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 v7; // x0
  __int64 v8; // x8

  v7 = ngtcp2_mem_malloc(a4, a2 + a3 + 64);
  *a1 = v7;
  if ( !v7 )
    return 4294966795LL;
  v8 = v7;
  *(_QWORD *)v8 = v8 + 64;
  *(_QWORD *)(v8 + 8) = a2;
  *(_QWORD *)(v8 + 16) = 0;
  *(_QWORD *)(v8 + 24) = v8 + 64 + a2;
  *(_QWORD *)(v8 + 32) = a3;
  *(_OWORD *)(v8 + 40) = xmmword_100612730;
  *(_BYTE *)(v8 + 56) = 0;
  return 0;
}
