// _nghttp3_conn_submit_request @ 0x100463a68
__int64 __fastcall nghttp3_conn_submit_request(
        __int64 a1,
        unsigned __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6)
{
  __int64 result; // x0
  __int64 v13; // x24
  __int64 v14; // [xsp+8h] [xbp-38h] BYREF

  if ( *(_DWORD *)(a1 + 2104) )
    sub_100526480();
  if ( !*(_QWORD *)(a1 + 2512) )
    sub_100526520();
  if ( (a2 & 0x8000000000000000LL) != 0 )
    sub_1005264F8();
  if ( a2 >> 62 )
    sub_1005264D0();
  if ( !(unsigned int)nghttp3_client_stream_bidi(a2) )
    sub_1005264A8();
  if ( (*(_WORD *)(a1 + 2108) & 0x20) != 0 )
    return 4294967185LL;
  v14 = nghttp3_map_find(a1 + 288, a2);
  if ( v14 )
    return 4294967192LL;
  result = nghttp3_conn_create_stream(a1, &v14, a2);
  if ( !(_DWORD)result )
  {
    v13 = v14;
    *(_DWORD *)(v14 + 600) = 9;
    *(_QWORD *)(v13 + 456) = a6;
    *(_BYTE *)(v13 + 52) = 1;
    nghttp3_http_record_request_method(v13, a3, a4);
    if ( !a5 )
      *(_WORD *)(v13 + 640) |= 8u;
    return sub_100463B8C(a1, v13, a3, a4, a5);
  }
  return result;
}
