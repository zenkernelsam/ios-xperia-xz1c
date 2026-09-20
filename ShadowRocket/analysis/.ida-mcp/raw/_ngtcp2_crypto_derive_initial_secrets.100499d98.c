// _ngtcp2_crypto_derive_initial_secrets @ 0x100499d98
__int64 __fastcall ngtcp2_crypto_derive_initial_secrets(__int64 a1, __int64 a2, char *a3, int a4, __int64 *a5, int a6)
{
  char *v11; // x19
  void *v12; // x4
  __int64 v13; // x0
  __int64 v15; // x0
  __int64 v16; // [xsp+0h] [xbp-1B0h] BYREF
  _QWORD v17[4]; // [xsp+10h] [xbp-1A0h] BYREF
  char v18; // [xsp+30h] [xbp-180h] BYREF
  __int16 v19; // [xsp+50h] [xbp-160h]
  char v20; // [xsp+52h] [xbp-15Eh]
  char v21[253]; // [xsp+53h] [xbp-15Dh] BYREF

  if ( a3 )
    v11 = a3;
  else
    v11 = &v18;
  ngtcp2_crypto_ctx_initial(&v16);
  if ( a4 == 1798521807 )
    v12 = &unk_10066FDB5;
  else
    v12 = &unk_10066FDA1;
  if ( (unsigned int)ngtcp2_crypto_hkdf_extract((__int64)v11, v17, (__int64)(a5 + 1), *a5, (__int64)v12, 20) )
    return 0xFFFFFFFFLL;
  v13 = a6 == 1 ? a1 : a2;
  v19 = 0x2000;
  v20 = 15;
  strcpy(v21, "tls13 client in");
  if ( (unsigned int)ngtcp2_crypto_hkdf_expand(v13, 32, v17) )
    return 0xFFFFFFFFLL;
  if ( a6 == 1 )
    v15 = a2;
  else
    v15 = a1;
  v19 = 0x2000;
  v20 = 15;
  strcpy(v21, "tls13 server in");
  if ( (unsigned int)ngtcp2_crypto_hkdf_expand(v15, 32, v17) )
    return 0xFFFFFFFFLL;
  else
    return 0;
}
