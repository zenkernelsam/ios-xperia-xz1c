// _nghttp3_stream_fill_outq @ 0x10046cc68
__int64 __fastcall nghttp3_stream_fill_outq(__int64 a1)
{
  __int64 *v2; // x20
  __int64 v3; // x8
  __int64 result; // x0
  int v5; // [xsp+Ch] [xbp-24h] BYREF

  if ( !*(_QWORD *)(a1 + 112) )
    return 0;
  do
  {
    if ( *(_QWORD *)(a1 + 464) > 0xFFFu )
      break;
    v2 = (__int64 *)nghttp3_ringbuf_get((_QWORD *)(a1 + 72), 0);
    v3 = *v2;
    if ( *v2 > 6 )
    {
      switch ( v3 )
      {
        case 7LL:
          result = nghttp3_stream_write_goaway(a1, v2);
          if ( (_DWORD)result )
            return result;
          break;
        case 12LL:
          result = nghttp3_stream_write_origin(a1, v2);
          if ( (_DWORD)result )
            return result;
          break;
        case 984832LL:
          result = nghttp3_stream_write_priority_update(a1, v2);
          if ( (_DWORD)result )
            return result;
          nghttp3_frame_priority_update_free((__int64)v2, *(_QWORD *)a1);
          break;
      }
    }
    else if ( v3 )
    {
      if ( v3 == 1 )
      {
        result = nghttp3_stream_write_headers(a1, v2);
        if ( (_DWORD)result )
          return result;
        nghttp3_frame_headers_free((__int64)v2, *(_QWORD *)a1);
      }
      else if ( v3 == 4 )
      {
        result = nghttp3_stream_write_settings(a1, v2);
        if ( (_DWORD)result )
          return result;
      }
    }
    else
    {
      result = nghttp3_stream_write_data(a1, &v5, v2);
      if ( (_DWORD)result || (*(_WORD *)(a1 + 640) & 4) != 0 || !v5 )
        return result;
    }
    nghttp3_ringbuf_pop_front((_QWORD *)(a1 + 72));
  }
  while ( *(_QWORD *)(a1 + 112) );
  return 0;
}
