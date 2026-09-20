// _nghttp3_stream_write_priority_update @ 0x10046d1c4
__int64 __fastcall nghttp3_stream_write_priority_update(__int64 a1, unsigned __int64 *a2)
{
  __int64 v4; // x0
  __int64 result; // x0
  __int64 chunk; // x21
  __int64 v7; // x0
  unsigned __int64 v8; // [xsp+0h] [xbp-50h] BYREF
  _BYTE v9[24]; // [xsp+8h] [xbp-48h] BYREF
  __int64 v10; // [xsp+20h] [xbp-30h]

  v4 = nghttp3_frame_write_priority_update_len(&v8, a2);
  result = nghttp3_stream_ensure_chunk(a1, v4);
  if ( !(_DWORD)result )
  {
    chunk = nghttp3_stream_get_chunk(a1);
    nghttp3_typed_buf_shared_init((__int64)v9, chunk);
    v7 = nghttp3_frame_write_priority_update(*(_BYTE **)(chunk + 24), a2, v8);
    *(_QWORD *)(chunk + 24) = v7;
    v10 = v7;
    return nghttp3_stream_outq_add(a1, v9);
  }
  return result;
}
