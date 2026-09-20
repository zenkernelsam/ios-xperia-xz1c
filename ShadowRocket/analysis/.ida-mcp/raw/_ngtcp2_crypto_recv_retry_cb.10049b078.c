// _ngtcp2_crypto_recv_retry_cb @ 0x10049b078
__int64 __fastcall ngtcp2_crypto_recv_retry_cb(__int64 a1, __int64 a2)
{
  int client_chosen_version2; // w0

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
                       (__int64 *)(a2 + 32)) )
    return 4294966794LL;
  else
    return 0;
}
