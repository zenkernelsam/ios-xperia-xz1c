// _nghttp3_conn_on_headers @ 0x10046310c
__int64 __fastcall nghttp3_conn_on_headers(__int64 a1, __int64 a2, __int64 a3, __int64 a4, __int64 a5)
{
  __int64 result; // x0
  int v10; // w8
  unsigned __int64 v11; // t2
  __int64 v12; // x23
  __int64 v13; // x24
  __int64 v14; // x8
  unsigned int (__fastcall *v15)(__int64, _QWORD, _QWORD, __int64, __int64, _QWORD, _QWORD, _QWORD); // x26
  __int64 v16; // x25
  __int64 v17; // x0
  __int64 v18; // x25
  _BOOL8 v19; // x4
  int v20; // w0
  int v21; // w25
  __int64 v22; // x0
  unsigned __int64 v23; // x22
  __int64 v24; // x0
  __int64 v25; // x1
  __int64 v26; // x2
  _QWORD v27[2]; // [xsp+0h] [xbp-90h] BYREF
  __int64 v28; // [xsp+10h] [xbp-80h]
  __int64 v29; // [xsp+18h] [xbp-78h]
  char v30; // [xsp+27h] [xbp-69h] BYREF
  __int64 v31; // [xsp+28h] [xbp-68h] BYREF
  __int64 v32; // [xsp+30h] [xbp-60h]
  unsigned int v33; // [xsp+38h] [xbp-58h]
  unsigned __int8 v34; // [xsp+3Ch] [xbp-54h]

  if ( !a4 && !(_DWORD)a5 )
    return 0;
  HIDWORD(v11) = *(_DWORD *)(a2 + 600) - 2;
  LODWORD(v11) = HIDWORD(v11);
  v10 = v11 >> 2;
  if ( v10 > 1 )
  {
    v12 = 0;
    if ( v10 != 2 )
    {
      if ( v10 == 3 )
        goto LABEL_10;
      goto LABEL_41;
    }
    v14 = 168;
    v13 = 0;
LABEL_13:
    v15 = *(unsigned int (__fastcall **)(__int64, _QWORD, _QWORD, __int64, __int64, _QWORD, _QWORD, _QWORD))(a1 + v14);
    nghttp3_buf_wrap_init(v27, a3, a4);
    v16 = v28;
    v29 = v27[1];
    v17 = nghttp3_buf_len((__int64)v27);
    result = nghttp3_qpack_decoder_read_request(a1 + 344, a2 + 264, &v31, &v30, v16, v17, a5);
    if ( result < 0 )
      return (int)result;
    while ( 1 )
    {
      v18 = v28 + result;
      v28 += result;
      if ( (v30 & 4) != 0 )
      {
        v23 = *(_QWORD *)(a1 + 2152);
        if ( v23 <= nghttp3_pq_size(a1 + 1688) )
          return -401;
        *(_WORD *)(a2 + 640) |= 0x10u;
        LODWORD(result) = nghttp3_conn_qpack_blocked_streams_push(a1, a2);
        if ( (_DWORD)result )
          return (int)result;
        return v28 - a3;
      }
      if ( (v30 & 2) != 0 )
      {
        nghttp3_qpack_stream_context_reset(a2 + 264);
        return v28 - a3;
      }
      if ( !result )
        return v28 - a3;
      if ( (v30 & 1) != 0 )
        break;
LABEL_32:
      v22 = nghttp3_buf_len((__int64)v27);
      result = nghttp3_qpack_decoder_read_request(a1 + 344, a2 + 264, &v31, &v30, v18, v22, a5);
      if ( result < 0 )
        return (int)result;
    }
    if ( *(_DWORD *)(a1 + 2104) )
      v19 = *(_BYTE *)(a1 + 2160) != 0;
    else
      v19 = 0;
    v20 = nghttp3_http_on_header(a2 + 608, &v31, v12, v13, v19);
    if ( v20 )
    {
      v21 = v20;
      if ( v20 == -105 )
      {
LABEL_30:
        nghttp3_rcbuf_decref(v31);
        nghttp3_rcbuf_decref(v32);
        if ( v21 )
          return v21;
        v18 = v28;
        goto LABEL_32;
      }
      if ( v20 != -106 )
      {
        nghttp3_unreachable_fail("nghttp3_conn.c", 1933, "conn_decode_headers");
        goto LABEL_41;
      }
    }
    else if ( v15 )
    {
      if ( v15(a1, *(_QWORD *)(a2 + 32), v33, v31, v32, v34, *(_QWORD *)(a1 + 2096), *(_QWORD *)(a2 + 456)) )
        v21 = -902;
      else
        v21 = 0;
      goto LABEL_30;
    }
    v21 = 0;
    goto LABEL_30;
  }
  if ( !v10 )
  {
    v13 = 0;
    v12 = 1;
    v14 = 168;
    goto LABEL_13;
  }
  if ( v10 == 1 )
  {
    v12 = 1;
LABEL_10:
    v13 = 1;
    v14 = 192;
    goto LABEL_13;
  }
LABEL_41:
  v24 = nghttp3_unreachable_fail("nghttp3_conn.c", 1872, "conn_decode_headers");
  return sub_100463388(v24, v25, v26);
}
