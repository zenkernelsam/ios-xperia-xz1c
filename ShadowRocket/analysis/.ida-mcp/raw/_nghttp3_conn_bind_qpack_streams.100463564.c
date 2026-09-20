// _nghttp3_conn_bind_qpack_streams @ 0x100463564
__int64 __fastcall nghttp3_conn_bind_qpack_streams(__int64 a1, unsigned __int64 a2, unsigned __int64 a3)
{
  __int64 result; // x0
  __int64 v7; // x0
  __int64 v8; // x0
  __int64 v9; // [xsp+8h] [xbp-28h] BYREF

  if ( (a2 & 0x8000000000000000LL) != 0 )
    sub_100526430();
  if ( a2 >> 62 )
    sub_100526408();
  if ( (a3 & 0x8000000000000000LL) != 0 )
    sub_1005263E0();
  if ( a3 >> 62 )
    sub_1005263B8();
  if ( !*(_DWORD *)(a1 + 2104) )
    goto LABEL_10;
  if ( !(unsigned int)nghttp3_server_stream_uni(a2) )
    sub_100526340();
  if ( !*(_DWORD *)(a1 + 2104) )
    goto LABEL_10;
  if ( !(unsigned int)nghttp3_server_stream_uni(a3) )
    sub_100526318();
  if ( !*(_DWORD *)(a1 + 2104) )
  {
LABEL_10:
    if ( !(unsigned int)nghttp3_client_stream_uni(a2) )
      sub_100526390();
    if ( !*(_DWORD *)(a1 + 2104) && !(unsigned int)nghttp3_client_stream_uni(a3) )
      sub_100526368();
  }
  if ( *(_QWORD *)(a1 + 2512) || *(_QWORD *)(a1 + 2520) )
    return 4294967194LL;
  result = nghttp3_conn_create_stream(a1, &v9, a2);
  if ( !(_DWORD)result )
  {
    v7 = v9;
    *(_QWORD *)(v9 + 504) = 2;
    *(_QWORD *)(a1 + 2512) = v7;
    result = nghttp3_stream_write_stream_type(v7);
    if ( !(_DWORD)result )
    {
      result = nghttp3_conn_create_stream(a1, &v9, a3);
      if ( !(_DWORD)result )
      {
        v8 = v9;
        *(_QWORD *)(v9 + 504) = 3;
        *(_QWORD *)(a1 + 2520) = v8;
        return nghttp3_stream_write_stream_type(v8);
      }
    }
  }
  return result;
}
