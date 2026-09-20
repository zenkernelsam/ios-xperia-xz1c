// _ngtcp2_crypto_read_write_crypto_data @ 0x10046e7b8
__int64 __fastcall ngtcp2_crypto_read_write_crypto_data(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 tls_native_handle2; // x19
  __int64 v9; // x0
  __int64 v10; // x0
  unsigned int v11; // w8
  __int64 v13; // x0
  unsigned int v14; // w0

  tls_native_handle2 = ngtcp2_conn_get_tls_native_handle2();
  if ( !a4
    || (v9 = ngtcp2_crypto_boringssl_from_ngtcp2_encryption_level(a2),
        (unsigned int)sub_10035BC38(tls_native_handle2, v9, a3, a4) == 1) )
  {
    if ( (unsigned int)ngtcp2_conn_get_handshake_completed2(a1) )
    {
LABEL_4:
      v10 = sub_10035BFEC(tls_native_handle2);
      if ( (_DWORD)v10 != 1 )
      {
        v11 = sub_10035CD3C(tls_native_handle2, v10) - 1;
        if ( v11 <= 5 )
          return dword_10066F9C0[v11];
        return 0xFFFFFFFFLL;
      }
    }
    else
    {
      while ( 1 )
      {
        v13 = sub_10035BDB4(tls_native_handle2);
        if ( (int)v13 > 0 )
        {
          if ( (unsigned int)sub_10035CC34(tls_native_handle2) )
            return 0;
          ngtcp2_conn_tls_handshake_completed(a1);
          goto LABEL_4;
        }
        v14 = sub_10035CD3C(tls_native_handle2, v13);
        if ( v14 != 15 )
          break;
        if ( (unsigned int)ngtcp2_conn_is_server2(a1) )
          sub_100527768();
        sub_10035CC9C(tls_native_handle2);
        if ( (unsigned int)ngtcp2_conn_tls_early_data_rejected(a1) )
          return 0xFFFFFFFFLL;
      }
      if ( v14 > 0x10 || ((1 << v14) & 0x1201C) == 0 )
        return 0xFFFFFFFFLL;
    }
    return 0;
  }
  return 0xFFFFFFFFLL;
}
