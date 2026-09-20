// _nghttp3_conn_read_stream2 @ 0x10046137c
__int64 __fastcall nghttp3_conn_read_stream2(__int64 a1, signed __int64 a2, void *a3, __int64 a4, int a5)
{
  __int64 v10; // x0
  int v11; // w26
  __int64 v12; // x25
  int v13; // w0
  int v14; // w0
  int v15; // w25
  __int64 result; // x0
  int v17; // w8
  __int64 v18; // x8
  __int64 v19; // [xsp+0h] [xbp-50h] BYREF
  __int64 v20; // [xsp+8h] [xbp-48h] BYREF

  if ( a2 < 0 )
    sub_100525DC8();
  if ( (unsigned __int64)a2 >> 62 )
    sub_100525DA0();
  v10 = nghttp3_map_find(a1 + 288, a2);
  v20 = v10;
  v11 = *(_DWORD *)(a1 + 2104);
  if ( !v10 )
  {
    if ( v11 )
    {
      if ( (unsigned int)nghttp3_client_stream_bidi(a2) )
      {
        v14 = sub_1004615A8(a1, a2);
        if ( v14 )
        {
          v15 = v14;
          if ( (unsigned int)nghttp3_err_is_fatal() )
            return v15;
        }
        v18 = *(_QWORD *)(a1 + 2400);
        if ( v18 <= a2 )
          v18 = a2;
        *(_QWORD *)(a1 + 2400) = v18;
        LODWORD(result) = nghttp3_conn_create_stream(a1, &v20, a2);
        if ( (_DWORD)result )
          return (int)result;
        if ( (*(_WORD *)(a1 + 2108) & 0x40) == 0 || *(_QWORD *)(a1 + 2528) > a2 )
          goto LABEL_36;
        *(_DWORD *)(v20 + 584) = 5;
        LODWORD(result) = nghttp3_conn_reject_stream(a1);
LABEL_33:
        if ( (_DWORD)result )
          return (int)result;
LABEL_36:
        v17 = 1;
        goto LABEL_37;
      }
      if ( (unsigned int)nghttp3_client_stream_uni(a2) )
      {
        if ( !a4 && a5 )
          return 0;
        LODWORD(result) = nghttp3_conn_create_stream(a1, &v20, a2);
        goto LABEL_33;
      }
    }
    else if ( (unsigned int)nghttp3_server_stream_uni(a2) )
    {
      if ( !a4 && a5 )
        return 0;
      LODWORD(result) = nghttp3_conn_create_stream(a1, &v20, a2);
      if ( (_DWORD)result )
        return (int)result;
      v17 = 9;
LABEL_37:
      v12 = v20;
      *(_DWORD *)(v20 + 600) = v17;
      if ( !a4 )
        goto LABEL_16;
      goto LABEL_38;
    }
    return -609;
  }
  v12 = v10;
  v13 = nghttp3_client_stream_bidi(a2);
  if ( v11 )
  {
    if ( !v13 && !(unsigned int)nghttp3_client_stream_uni(a2) )
      sub_100525D50();
  }
  else if ( !v13 && !(unsigned int)nghttp3_server_stream_uni(a2) )
  {
    sub_100525D78();
  }
  if ( !a4 )
  {
LABEL_16:
    if ( !a5 )
      return 0;
  }
LABEL_38:
  if ( (unsigned int)nghttp3_stream_uni(a2) )
    return nghttp3_conn_read_uni(a1, v12, a3);
  if ( a5 )
    *(_WORD *)(v12 + 640) |= 0x20u;
  return nghttp3_conn_read_bidi(a1, (int)&v19, v12, a3);
}
