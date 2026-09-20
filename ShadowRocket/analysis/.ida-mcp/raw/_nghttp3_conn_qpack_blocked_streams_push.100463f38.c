// _nghttp3_conn_qpack_blocked_streams_push @ 0x100463f38
__int64 __fastcall nghttp3_conn_qpack_blocked_streams_push(__int64 a1, __int64 a2)
{
  __int64 v2; // x1
  __int64 v3; // t1

  v3 = *(_QWORD *)(a2 + 56);
  v2 = a2 + 56;
  if ( v3 != -1 )
    sub_100526598(a1, v2);
  return nghttp3_pq_push(a1 + 1688, v2);
}
