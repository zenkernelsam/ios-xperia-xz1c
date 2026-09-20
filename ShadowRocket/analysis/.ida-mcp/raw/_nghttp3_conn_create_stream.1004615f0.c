// _nghttp3_conn_create_stream @ 0x1004615f0
__int64 __fastcall nghttp3_conn_create_stream(__int64 a1, _QWORD *a2, __int64 a3)
{
  __int64 v6; // x22
  __int64 v7; // x2
  __int64 v8; // x0
  __int64 v10; // [xsp+8h] [xbp-28h] BYREF

  v6 = nghttp3_stream_new(&v10, a3, &off_1007346F8, a1, a1 + 64, *(_QWORD *)(a1 + 2088));
  if ( !(_DWORD)v6 )
  {
    v7 = v10;
    *(_QWORD *)(v10 + 448) = a1;
    v8 = nghttp3_map_insert(a1 + 288, *(_QWORD *)(v7 + 32));
    if ( (_DWORD)v8 )
    {
      v6 = v8;
      nghttp3_stream_del(v10);
    }
    else
    {
      if ( *(_DWORD *)(a1 + 2104) && (unsigned int)nghttp3_client_stream_bidi(a3) )
        ++*(_QWORD *)(a1 + 2352);
      v6 = 0;
      *a2 = v10;
    }
  }
  return v6;
}
