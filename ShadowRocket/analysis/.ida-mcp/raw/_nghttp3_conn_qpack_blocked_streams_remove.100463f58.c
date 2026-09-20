// _nghttp3_conn_qpack_blocked_streams_remove @ 0x100463f58
__int64 __fastcall nghttp3_conn_qpack_blocked_streams_remove(__int64 a1, __int64 a2)
{
  __int64 v4; // x19
  __int64 v5; // t1

  if ( (unsigned int)nghttp3_pq_empty(a1 + 1688) )
    sub_1005265C0();
  v5 = *(_QWORD *)(a2 + 56);
  v4 = a2 + 56;
  if ( v5 == -1 )
    sub_1005265E8();
  return nghttp3_pq_remove(a1 + 1688, v4);
}
