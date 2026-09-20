// _ngtcp2_conn_set_stream_user_data @ 0x10047db34
__int64 __fastcall ngtcp2_conn_set_stream_user_data(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v4; // x0
  __int64 v5; // x8

  v4 = ngtcp2_map_find(a1 + 8160);
  if ( !v4 )
    return 4294967076LL;
  v5 = v4;
  *(_QWORD *)(v5 + 184) = a3;
  return 0;
}
