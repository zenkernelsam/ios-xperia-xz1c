// _ngtcp2_crypto_client_initial_cb @ 0x10049afc0
__int64 __fastcall ngtcp2_crypto_client_initial_cb(__int64 a1)
{
  __int64 *dcid2; // x21
  __int64 tls_native_handle2; // x20
  int client_chosen_version2; // w0
  __int64 v5; // x20
  int v6; // w0

  dcid2 = (__int64 *)ngtcp2_conn_get_dcid2();
  tls_native_handle2 = ngtcp2_conn_get_tls_native_handle2(a1);
  client_chosen_version2 = ngtcp2_conn_get_client_chosen_version2(a1);
  if ( (unsigned int)ngtcp2_crypto_derive_and_install_initial_key(
                       a1,
                       0,
                       0,
                       0,
                       0,
                       0,
                       0,
                       0,
                       0,
                       0,
                       client_chosen_version2,
                       dcid2) )
    return 4294966794LL;
  v6 = sub_10049A718(a1, tls_native_handle2);
  v5 = 4294966794LL;
  if ( !v6 )
  {
    if ( (unsigned int)ngtcp2_crypto_read_write_crypto_data(a1, 0, 0, 0) )
      return 4294966794LL;
    else
      return 0;
  }
  return v5;
}
