// _nghttp3_stream_del @ 0x10046c960
__int64 *__fastcall nghttp3_stream_del(__int64 *result)
{
  __int64 *v1; // x19
  __int64 v2; // x22
  unsigned __int64 v3; // x20
  __int64 v4; // x21
  __int64 v5; // x0
  __int64 v6; // x22
  unsigned __int64 v7; // x20
  __int64 v8; // x21
  __int64 v9; // x0
  __int64 v10; // x23
  unsigned __int64 v11; // x20
  __int64 v12; // x21
  __int64 v13; // x24
  _QWORD *v14; // x22
  __int64 v15; // x22
  unsigned __int64 v16; // x20
  __int64 v17; // x21
  _QWORD *v18; // x0

  if ( result )
  {
    v1 = result;
    nghttp3_qpack_stream_context_free((__int64)(result + 33));
    v2 = v1[32];
    if ( v2 )
    {
      v3 = 0;
      v4 = *v1;
      do
      {
        v5 = nghttp3_ringbuf_get(v1 + 27, v3);
        nghttp3_buf_free(v5, v4);
        ++v3;
      }
      while ( v2 != v3 );
    }
    nghttp3_ringbuf_free(v1 + 27);
    v6 = v1[26];
    if ( v6 )
    {
      v7 = 0;
      v8 = *v1;
      do
      {
        v9 = nghttp3_ringbuf_get(v1 + 21, v7);
        if ( !*(_DWORD *)(v9 + 32) )
          nghttp3_buf_free(v9, v8);
        ++v7;
      }
      while ( v6 != v7 );
    }
    nghttp3_ringbuf_free(v1 + 21);
    v10 = v1[20];
    if ( v10 )
    {
      v11 = 0;
      v12 = *v1;
      v13 = v1[1];
      do
      {
        v14 = (_QWORD *)nghttp3_ringbuf_get(v1 + 15, v11);
        if ( nghttp3_buf_cap(v14) == 256 )
          nghttp3_opl_push((_QWORD *)(v13 + 56), (_QWORD *)*v14);
        else
          nghttp3_buf_free((__int64)v14, v12);
        ++v11;
      }
      while ( v10 != v11 );
    }
    nghttp3_ringbuf_free(v1 + 15);
    v15 = v1[14];
    if ( v15 )
    {
      v16 = 0;
      v17 = *v1;
      do
      {
        v18 = (_QWORD *)nghttp3_ringbuf_get(v1 + 9, v16);
        if ( *v18 == 984832 )
        {
          nghttp3_frame_priority_update_free((__int64)v18, v17);
        }
        else if ( *v18 == 1 )
        {
          nghttp3_frame_headers_free((__int64)v18, v17);
        }
        ++v16;
      }
      while ( v15 != v16 );
    }
    nghttp3_ringbuf_free(v1 + 9);
    nghttp3_tnode_free(v1 + 3);
    return nghttp3_opl_push((_QWORD *)(v1[2] + 56), v1);
  }
  return result;
}
