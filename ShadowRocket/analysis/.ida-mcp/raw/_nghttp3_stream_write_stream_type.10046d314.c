// _nghttp3_stream_write_stream_type @ 0x10046d314
__int64 __fastcall nghttp3_stream_write_stream_type(__int64 a1, __int64 a2)
{
  __int64 v3; // x0
  __int64 result; // x0
  __int64 chunk; // x20
  __int64 v6; // x0
  _BYTE v7[24]; // [xsp+8h] [xbp-38h] BYREF
  __int64 v8; // [xsp+20h] [xbp-20h]

  v3 = nghttp3_put_uvarintlen(*(_QWORD *)(a1 + 504), a2);
  result = nghttp3_stream_ensure_chunk(a1, v3);
  if ( !(_DWORD)result )
  {
    chunk = nghttp3_stream_get_chunk(a1);
    nghttp3_typed_buf_shared_init((__int64)v7, chunk);
    v6 = nghttp3_put_uvarint(*(_BYTE **)(chunk + 24), *(_QWORD *)(a1 + 504));
    *(_QWORD *)(chunk + 24) = v6;
    v8 = v6;
    return nghttp3_stream_outq_add(a1, v7);
  }
  return result;
}
