// _nghttp3_qpack_encoder_cancel_stream @ 0x10046a100
__int64 __fastcall nghttp3_qpack_encoder_cancel_stream(_QWORD *a1, __int64 a2)
{
  __int64 result; // x0
  __int64 *v4; // x20
  __int64 v5; // x21
  unsigned __int64 v6; // x22

  result = nghttp3_map_find(a1 + 78, a2);
  if ( result )
  {
    v4 = (__int64 *)result;
    v5 = a1[6];
    v6 = a1[106];
    if ( v6 < nghttp3_qpack_stream_get_max_cnt(result) )
      nghttp3_qpack_encoder_unblock_stream((__int64)a1, v4);
    sub_10046A08C(a1, v4);
    return nghttp3_qpack_stream_del((__int64)v4, v5);
  }
  return result;
}
