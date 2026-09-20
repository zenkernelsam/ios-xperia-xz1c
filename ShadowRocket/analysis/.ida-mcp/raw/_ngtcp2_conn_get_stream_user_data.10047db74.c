// _ngtcp2_conn_get_stream_user_data @ 0x10047db74
__int64 __fastcall ngtcp2_conn_get_stream_user_data(__int64 a1)
{
  __int64 result; // x0

  result = ngtcp2_map_find(a1 + 8160);
  if ( result )
    return *(_QWORD *)(result + 184);
  return result;
}
