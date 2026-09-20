// _ngtcp2_conn_shutdown_stream_write @ 0x10047c94c
__int64 __fastcall ngtcp2_conn_shutdown_stream_write(__int64 a1, __int64 a2, char a3, __int64 a4)
{
  __int64 result; // x0

  if ( (a3 & 2) != 0 && (a3 & 1) != *(_DWORD *)(a1 + 9992) )
    return 4294967095LL;
  result = ngtcp2_map_find(a1 + 8160);
  if ( result )
    return sub_10047C8CC(a1, result, a4);
  return result;
}
