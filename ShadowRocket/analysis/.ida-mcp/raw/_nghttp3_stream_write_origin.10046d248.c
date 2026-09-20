// _nghttp3_stream_write_origin @ 0x10046d248
__int64 __fastcall nghttp3_stream_write_origin(__int64 a1, __int64 a2)
{
  __int64 v4; // x0
  __int64 result; // x0
  __int64 chunk; // x21
  __int64 v7; // x0
  __int64 v8; // x2
  _BYTE v9[24]; // [xsp+8h] [xbp-68h] BYREF
  __int64 v10; // [xsp+20h] [xbp-50h]
  _QWORD v11[4]; // [xsp+30h] [xbp-40h] BYREF

  v4 = nghttp3_frame_write_hd_len(*(_QWORD *)a2, *(_QWORD *)(a2 + 16));
  result = nghttp3_stream_ensure_chunk(a1, v4);
  if ( !(_DWORD)result )
  {
    chunk = nghttp3_stream_get_chunk(a1);
    nghttp3_typed_buf_shared_init((__int64)v9, chunk);
    v7 = nghttp3_frame_write_hd(*(_BYTE **)(chunk + 24), *(_QWORD *)a2, *(_QWORD *)(a2 + 16));
    *(_QWORD *)(chunk + 24) = v7;
    v10 = v7;
    result = nghttp3_stream_outq_add(a1, v9);
    if ( !(_DWORD)result )
    {
      v8 = *(_QWORD *)(a2 + 16);
      if ( v8 )
      {
        nghttp3_buf_wrap_init(v11, *(_QWORD *)(a2 + 8), v8);
        v11[3] = v11[1];
        nghttp3_typed_buf_init((__int64)v9, (__int64)v11, 3);
        return nghttp3_stream_outq_add(a1, v9);
      }
      else
      {
        return 0;
      }
    }
  }
  return result;
}
