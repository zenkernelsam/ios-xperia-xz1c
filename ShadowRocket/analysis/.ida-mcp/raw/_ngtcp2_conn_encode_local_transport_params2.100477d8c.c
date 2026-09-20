// _ngtcp2_conn_encode_local_transport_params2 @ 0x100477d8c
__int64 __fastcall ngtcp2_conn_encode_local_transport_params2(__int64 a1, __int64 a2, __int64 a3)
{
  return ngtcp2_transport_params_encode_versioned(a2, a3, 1, a1 + 6936);
}
