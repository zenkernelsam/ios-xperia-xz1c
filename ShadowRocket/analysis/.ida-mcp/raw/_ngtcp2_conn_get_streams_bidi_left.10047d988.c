// _ngtcp2_conn_get_streams_bidi_left @ 0x10047d988
unsigned __int64 __fastcall ngtcp2_conn_get_streams_bidi_left(__int64 a1)
{
  unsigned __int64 v2; // x0
  unsigned __int64 v3; // x8
  bool v4; // cf
  unsigned __int64 v5; // x8

  v2 = ngtcp2_ord_stream_id(*(_QWORD *)(a1 + 7288));
  v3 = *(_QWORD *)(a1 + 7280);
  v4 = v3 >= v2;
  v5 = v3 - v2;
  if ( v4 )
    return v5 + 1;
  else
    return 0;
}
