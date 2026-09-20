// _ngtcp2_crypto_set_remote_transport_params @ 0x10046e914
__int64 __fastcall ngtcp2_crypto_set_remote_transport_params(__int64 a1, __int64 a2)
{
  __int64 result; // x0
  __int64 v4; // [xsp+0h] [xbp-20h] BYREF
  __int64 v5; // [xsp+8h] [xbp-18h] BYREF

  sub_10035CBE0(a2, &v5, &v4);
  result = ngtcp2_conn_decode_and_set_remote_transport_params(a1, v5, v4);
  if ( (_DWORD)result )
  {
    ngtcp2_conn_set_tls_error(a1, result);
    return 0xFFFFFFFFLL;
  }
  return result;
}
