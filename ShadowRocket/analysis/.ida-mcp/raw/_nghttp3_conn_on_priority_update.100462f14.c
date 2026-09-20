// _nghttp3_conn_on_priority_update @ 0x100462f14
__int64 __fastcall nghttp3_conn_on_priority_update(__int64 a1, _QWORD *a2)
{
  __int64 v4; // x21
  __int64 v5; // x22
  __int64 v7; // x0
  __int64 v8; // x0
  __int64 v9; // x8
  __int64 v10; // x8
  __int64 v11; // [xsp+8h] [xbp-28h] BYREF

  if ( !*(_DWORD *)(a1 + 2104) )
    sub_1005261D8();
  if ( *a2 != 984832 )
    sub_100526188();
  v4 = a2[1];
  if ( !(unsigned int)nghttp3_client_stream_bidi(v4)
    || (unsigned __int64)nghttp3_ord_stream_id(v4) > *(_QWORD *)(a1 + 2344) )
  {
    return 4294966689LL;
  }
  v7 = nghttp3_map_find(a1 + 288, v4);
  v11 = v7;
  if ( !v7 )
  {
    if ( (*(_WORD *)(a1 + 2108) & 0x40) == 0 || *(_QWORD *)(a1 + 2528) > v4 )
    {
      v8 = sub_1004615A8(a1, v4);
      if ( !(_DWORD)v8 )
      {
        v9 = *(_QWORD *)(a1 + 2400);
        if ( v9 <= v4 )
          v9 = v4;
        *(_QWORD *)(a1 + 2400) = v9;
        v5 = nghttp3_conn_create_stream(a1, &v11, v4);
        if ( !(_DWORD)v5 )
        {
          v10 = v11;
          *(_QWORD *)(v11 + 48) = a2[2];
          *(_WORD *)(v10 + 640) |= 0x800u;
          *(_DWORD *)(v10 + 600) = 1;
        }
        return v5;
      }
      v5 = v8;
      if ( (unsigned int)nghttp3_err_is_fatal() )
        return v5;
      if ( (_DWORD)v5 != -104 )
        sub_1005261B0();
    }
    return 0;
  }
  if ( (*(_WORD *)(v7 + 640) & 0x400) != 0 )
    return 0;
  *(_WORD *)(v7 + 640) |= 0x800u;
  return sub_100463388(a1, v7, a2 + 2);
}
