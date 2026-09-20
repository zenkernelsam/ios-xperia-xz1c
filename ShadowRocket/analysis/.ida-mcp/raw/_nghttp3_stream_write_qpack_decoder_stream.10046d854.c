// _nghttp3_stream_write_qpack_decoder_stream @ 0x10046d854
unsigned __int64 __fastcall nghttp3_stream_write_qpack_decoder_stream(_QWORD *a1)
{
  __int64 v1; // x21
  unsigned __int64 result; // x0
  __int64 v4; // x1
  __int64 chunk; // x20
  _BYTE v6[24]; // [xsp+8h] [xbp-48h] BYREF
  __int64 v7; // [xsp+20h] [xbp-30h]

  v1 = a1[56];
  if ( !v1 )
    sub_100527560();
  if ( *(_QWORD **)(v1 + 2520) != a1 )
    sub_100527538();
  result = nghttp3_qpack_decoder_get_decoder_streamlen2(v1 + 344);
  if ( result )
  {
    result = nghttp3_stream_ensure_chunk((__int64)a1, result);
    if ( !(_DWORD)result )
    {
      chunk = nghttp3_stream_get_chunk((__int64)a1, v4);
      nghttp3_typed_buf_shared_init((__int64)v6, chunk);
      nghttp3_qpack_decoder_write_decoder((_QWORD *)(v1 + 344), chunk);
      v7 = *(_QWORD *)(chunk + 24);
      return nghttp3_stream_outq_add(a1, (__int64)v6);
    }
  }
  return result;
}
