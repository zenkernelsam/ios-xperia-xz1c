// _ngtcp2_conn_tls_handshake_completed @ 0x1004760e8
__int64 __fastcall ngtcp2_conn_tls_handshake_completed(__int64 result)
{
  int v1; // w8

  v1 = *(_DWORD *)(result + 9984);
  *(_DWORD *)(result + 9984) = v1 | 1;
  if ( *(_DWORD *)(result + 9992) )
    *(_DWORD *)(result + 9984) = v1 | 0x81;
  return result;
}
