// _nghttp3_stream_write_header_block @ 0x10046d5b4
__int64 __fastcall nghttp3_stream_write_header_block(
        _QWORD *a1,
        __int64 a2,
        _QWORD *a3,
        __int64 a4,
        __int64 a5,
        unsigned __int64 a6,
        __int64 a7,
        __int64 a8)
{
  __int64 result; // x0
  size_t v17; // x26
  size_t v18; // x25
  unsigned __int64 v19; // x22
  __int64 v20; // x0
  size_t v21; // x8
  __int64 v22; // x1
  __int64 chunk; // x27
  char *v24; // x0
  __int64 *v25; // x0
  __n128 v26; // q0
  char *v27; // x0
  __int64 v28; // x1
  __int64 v29; // x23
  char *v30; // x0
  _BYTE v31[24]; // [xsp+0h] [xbp-B0h] BYREF
  char *v32; // [xsp+18h] [xbp-98h]
  __int128 v33; // [xsp+28h] [xbp-88h] BYREF
  const void *v34; // [xsp+38h] [xbp-78h]
  _BYTE v35[16]; // [xsp+48h] [xbp-68h] BYREF

  nghttp3_buf_wrap_init(&v33, (__int64)v35, 16);
  result = nghttp3_qpack_encoder_encode(a2, (__int64)&v33, a4, a5, a1[4], a7, a8);
  if ( (_DWORD)result )
    return result;
  v17 = nghttp3_buf_len((__int64)&v33);
  v18 = nghttp3_buf_len(a4);
  v19 = nghttp3_buf_len(a5);
  v20 = nghttp3_frame_write_hd_len(a6, v18 + v17);
  v21 = v18 >= 0x81 ? 0LL : v18;
  result = nghttp3_stream_ensure_chunk((__int64)a1, v20 + v17 + v21);
  if ( (_DWORD)result )
    return result;
  chunk = nghttp3_stream_get_chunk((__int64)a1, v22);
  nghttp3_typed_buf_shared_init((__int64)v31, chunk);
  v24 = (char *)nghttp3_frame_write_hd(*(_BYTE **)(chunk + 24), a6, v18 + v17);
  *(_QWORD *)(chunk + 24) = v24;
  *(_QWORD *)(chunk + 24) = nghttp3_cpymem(v24, v34, v17);
  v26.n128_f64[0] = nghttp3_buf_init(&v33);
  if ( v18 < 0x81 )
  {
    if ( v18 )
    {
      v27 = nghttp3_cpymem(*(char **)(chunk + 24), *(const void **)(a4 + 16), v18);
      *(_QWORD *)(chunk + 24) = v27;
      v32 = v27;
      result = nghttp3_stream_outq_add(a1, (__int64)v31);
      if ( (_DWORD)result )
        return result;
      v25 = nghttp3_buf_reset((__int64 *)a4);
    }
  }
  else
  {
    v32 = *(char **)(chunk + 24);
    result = nghttp3_stream_outq_add(a1, (__int64)v31);
    if ( (_DWORD)result )
      return result;
    nghttp3_typed_buf_init((__int64)v31, a4, 0);
    result = nghttp3_stream_outq_add(a1, (__int64)v31);
    if ( (_DWORD)result )
      return result;
    v26.n128_f64[0] = nghttp3_buf_init((_OWORD *)a4);
  }
  if ( v19 < 0x81 )
  {
    if ( !v19 )
      goto LABEL_23;
    if ( !a3 )
      sub_100527470(v25, v26);
    result = nghttp3_stream_ensure_chunk((__int64)a3, v19);
    if ( !(_DWORD)result )
    {
      v29 = nghttp3_stream_get_chunk((__int64)a3, v28);
      nghttp3_typed_buf_shared_init((__int64)v31, v29);
      v30 = nghttp3_cpymem(*(char **)(v29 + 24), *(const void **)(a5 + 16), v19);
      *(_QWORD *)(v29 + 24) = v30;
      v32 = v30;
      result = nghttp3_stream_outq_add(a3, (__int64)v31);
      if ( !(_DWORD)result )
      {
        nghttp3_buf_reset((__int64 *)a5);
        goto LABEL_23;
      }
    }
  }
  else
  {
    if ( !a3 )
      sub_100527510(v25, v26);
    nghttp3_typed_buf_init((__int64)v31, a5, 0);
    result = nghttp3_stream_outq_add(a3, (__int64)v31);
    if ( !(_DWORD)result )
    {
      nghttp3_buf_init((_OWORD *)a5);
LABEL_23:
      if ( nghttp3_buf_len((__int64)&v33) )
        sub_100527498();
      if ( nghttp3_buf_len(a4) )
        sub_1005274C0();
      result = nghttp3_buf_len(a5);
      if ( result )
        sub_1005274E8();
    }
  }
  return result;
}
