// _ngtcp2_conn_decode_and_set_remote_transport_params @ 0x100477d18
__int64 __fastcall ngtcp2_conn_decode_and_set_remote_transport_params(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 result; // x0
  _BYTE v5[344]; // [xsp+0h] [xbp-170h] BYREF

  result = ngtcp2_transport_params_decode_versioned(1, v5, a2, a3);
  if ( !(_DWORD)result )
    return ngtcp2_conn_set_remote_transport_params(a1, (__int64)v5);
  return result;
}
