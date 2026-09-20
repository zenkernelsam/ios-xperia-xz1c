// _nghttp3_conn_bind_control_stream @ 0x10046344c
__int64 __fastcall nghttp3_conn_bind_control_stream(__int64 a1, unsigned __int64 a2)
{
  __int64 result; // x0
  __int64 v5; // x20
  _QWORD *v6; // x8
  _QWORD *v7; // x8
  __int128 v8; // q0
  _QWORD *v9; // [xsp+10h] [xbp-20h] BYREF
  __int64 v10; // [xsp+18h] [xbp-18h] BYREF

  if ( (a2 & 0x8000000000000000LL) != 0 )
    sub_1005262F0();
  if ( a2 >> 62 )
    sub_1005262C8();
  if ( !*(_DWORD *)(a1 + 2104) )
    goto LABEL_6;
  if ( !(unsigned int)nghttp3_server_stream_uni(a2) )
    sub_100526250();
  if ( !*(_DWORD *)(a1 + 2104) )
  {
LABEL_6:
    if ( !(unsigned int)nghttp3_client_stream_uni(a2) )
      sub_1005262A0();
  }
  if ( *(_QWORD *)(a1 + 2504) )
    return 4294967194LL;
  result = nghttp3_conn_create_stream(a1, &v10, a2);
  if ( !(_DWORD)result )
  {
    v5 = v10;
    *(_QWORD *)(v10 + 504) = 0;
    *(_QWORD *)(a1 + 2504) = v5;
    result = nghttp3_stream_write_stream_type(v5);
    if ( !(_DWORD)result )
    {
      result = nghttp3_stream_frq_emplace(v5, &v9);
      if ( !(_DWORD)result )
      {
        v6 = v9;
        *v9 = 4;
        v6[1] = 0;
        v6[2] = 0;
        v6[3] = a1 + 2128;
        if ( *(_QWORD *)(a1 + 2168) )
        {
          if ( !*(_DWORD *)(a1 + 2104) )
            sub_100526278();
          result = nghttp3_stream_frq_emplace(v5, &v9);
          if ( !(_DWORD)result )
          {
            v7 = v9;
            v8 = *(_OWORD *)*(_QWORD *)(a1 + 2168);
            *v9 = 12;
            *(_OWORD *)(v7 + 1) = v8;
          }
        }
        else
        {
          return 0;
        }
      }
    }
  }
  return result;
}
