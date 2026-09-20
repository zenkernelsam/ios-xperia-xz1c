// _ngtcp2_crypto_derive_packet_protection_key @ 0x100499f28
__int64 __fastcall ngtcp2_crypto_derive_packet_protection_key(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        int a4,
        _QWORD *a5,
        _QWORD *a6,
        __int64 a7,
        __int64 a8)
{
  __int64 v15; // x20
  unsigned __int64 v16; // x26
  const char *v17; // x5
  __int64 v18; // x6
  const char *v19; // x8
  __int64 v20; // x28
  const char *v21; // x5
  __int64 v22; // x1
  __int64 result; // x0
  __int64 v24; // [xsp+0h] [xbp-60h]

  v15 = ngtcp2_crypto_aead_keylen(a5);
  v16 = ngtcp2_crypto_aead_noncelen(a5);
  if ( a4 == 1798521807 )
    v17 = "quicv2 key";
  else
    v17 = "quic key";
  if ( a4 == 1798521807 )
    v18 = 10;
  else
    v18 = 8;
  v19 = "quic hp";
  if ( a4 == 1798521807 )
    v19 = "quicv2 hp";
  v24 = (__int64)v19;
  if ( a4 == 1798521807 )
    v20 = 9;
  else
    v20 = 7;
  if ( (unsigned int)ngtcp2_crypto_hkdf_expand_label(a1, v15, a6, a7, a8, (__int64)v17, v18)
    || (a4 != 1798521807 ? (v21 = "quic iv") : (v21 = "quicv2 iv"),
        v16 <= 8 ? (v22 = 8) : (v22 = v16),
        (unsigned int)ngtcp2_crypto_hkdf_expand_label(a2, v22, a6, a7, a8, (__int64)v21, v20)) )
  {
    ngtcp2_secure_clear(a1, v15);
    if ( !a3 )
      return 0xFFFFFFFFLL;
LABEL_21:
    ngtcp2_secure_clear(a3, v15);
    return 0xFFFFFFFFLL;
  }
  if ( !a3 )
    return 0;
  result = ngtcp2_crypto_hkdf_expand_label(a3, v15, a6, a7, a8, v24, v20);
  if ( (_DWORD)result )
  {
    ngtcp2_secure_clear(a1, v15);
    goto LABEL_21;
  }
  return result;
}
