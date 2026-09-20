// _nghttp3_conn_add_ack_offset @ 0x100463a2c
__int64 __fastcall nghttp3_conn_add_ack_offset(__int64 a1, __int64 a2)
{
  __int64 result; // x0

  result = nghttp3_map_find(a1 + 288, a2);
  if ( result )
    return nghttp3_stream_update_ack_offset();
  return result;
}
