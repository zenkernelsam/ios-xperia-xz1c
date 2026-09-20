// _nghttp3_conn_add_write_offset @ 0x100463948
__int64 __fastcall nghttp3_conn_add_write_offset(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v5; // x0
  __int64 v6; // x20

  v5 = nghttp3_map_find(a1 + 288, a2);
  if ( v5 )
  {
    v6 = v5;
    nghttp3_stream_add_outq_offset(v5, a3);
    *(_QWORD *)(v6 + 496) += a3;
    if ( (unsigned int)nghttp3_client_stream_bidi(*(_QWORD *)(v6 + 32)) )
    {
      if ( (unsigned int)nghttp3_stream_require_schedule(v6) )
      {
        if ( *(_QWORD *)(v6 + 496) >= 0x320u )
          return nghttp3_conn_schedule_stream(a1, v6);
      }
      else
      {
        nghttp3_conn_unschedule_stream(a1, v6);
      }
    }
  }
  return 0;
}
