// _ngtcp2_crypto_recv_crypto_data_cb @ 0x10049b144
__int64 __fastcall ngtcp2_crypto_recv_crypto_data_cb(__int64 a1, __int64 a2, __int64 a3, __int64 a4, __int64 a5)
{
  int v6; // w0
  __int64 result; // x0

  v6 = ngtcp2_crypto_read_write_crypto_data(a1, a2, a4, a5);
  if ( (unsigned int)(v6 + 10002) < 2 || v6 == 0 )
    return 0;
  LODWORD(result) = ngtcp2_conn_get_tls_error2(a1);
  if ( (_DWORD)result )
    return (unsigned int)result;
  else
    return 4294967083LL;
}
