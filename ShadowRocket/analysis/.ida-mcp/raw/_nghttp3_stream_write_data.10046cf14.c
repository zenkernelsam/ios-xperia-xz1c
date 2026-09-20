// _nghttp3_stream_write_data @ 0x10046cf14
__int64 __fastcall nghttp3_stream_write_data(__int64 a1, _DWORD *a2, __int64 a3)
{
  __int64 (__fastcall *v4)(__int64, _QWORD, char *, __int64, int *, _QWORD, _QWORD); // x8
  __int64 v5; // x0
  __int64 v7; // x0
  __int64 v8; // x20
  unsigned __int64 v9; // x1
  char v10; // w8
  unsigned __int64 v11; // x8
  __int64 result; // x0
  __int64 v13; // x0
  __int64 chunk; // x21
  __int64 v15; // x0
  __int64 *v16; // x8
  __int64 *v17; // x21
  __int64 v18; // x2
  __int64 v19; // t1
  int v20; // [xsp+4h] [xbp-FCh] BYREF
  unsigned __int64 v21; // [xsp+8h] [xbp-F8h] BYREF
  __int128 v22; // [xsp+10h] [xbp-F0h] BYREF
  __int64 v23; // [xsp+28h] [xbp-D8h]
  _BYTE v24[24]; // [xsp+30h] [xbp-D0h] BYREF
  __int64 v25; // [xsp+48h] [xbp-B8h]
  char v26[8]; // [xsp+58h] [xbp-A8h] BYREF
  _BYTE v27[120]; // [xsp+60h] [xbp-A0h] BYREF

  v4 = *(__int64 (__fastcall **)(__int64, _QWORD, char *, __int64, int *, _QWORD, _QWORD))(a3 + 8);
  v5 = *(_QWORD *)(a1 + 448);
  v20 = 0;
  if ( (*(_WORD *)(a1 + 640) & 4) != 0 )
    sub_100527358(v5);
  if ( !v4 )
    sub_1005273F8(v5);
  if ( !v5 )
    sub_1005273D0();
  *a2 = 0;
  v7 = v4(v5, *(_QWORD *)(a1 + 32), v26, 8, &v20, *(_QWORD *)(v5 + 2096), *(_QWORD *)(a1 + 456));
  v8 = v7;
  if ( v7 < 0 )
  {
    if ( v7 != -103 )
      return 4294966394LL;
    *(_WORD *)(a1 + 640) |= 4u;
    return 0;
  }
  if ( (unsigned int)nghttp3_vec_len_uvarint(&v21, v26, v7) == -1 )
    return 4294967184LL;
  v9 = v21;
  v10 = v20;
  if ( !v21 && (v20 & 1) == 0 )
    sub_1005273A8();
  if ( (v20 & 1) != 0 )
  {
    *a2 = 1;
    if ( (v10 & 2) != 0 )
    {
      if ( !v9 )
        return 0;
    }
    else
    {
      *(_WORD *)(a1 + 640) |= 8u;
      if ( !v9 )
      {
        v11 = *(_QWORD *)(a1 + 208);
        if ( !v11 || *(_QWORD *)(a1 + 472) >= v11 )
        {
          nghttp3_buf_init(&v22);
          nghttp3_typed_buf_init((__int64)v24, (__int64)&v22, 0);
          return nghttp3_stream_outq_add(a1, v24);
        }
        return 0;
      }
    }
  }
  v13 = nghttp3_frame_write_hd_len(0, v9);
  result = nghttp3_stream_ensure_chunk(a1, v13);
  if ( (_DWORD)result )
    return result;
  chunk = nghttp3_stream_get_chunk(a1);
  nghttp3_typed_buf_shared_init((__int64)v24, chunk);
  v15 = nghttp3_frame_write_hd(*(_BYTE **)(chunk + 24), 0, v21);
  *(_QWORD *)(chunk + 24) = v15;
  v25 = v15;
  result = nghttp3_stream_outq_add(a1, v24);
  if ( (_DWORD)result )
    return result;
  if ( !v21 )
    sub_100527380();
  if ( !v8 )
    return 0;
  v16 = (__int64 *)v27;
  v17 = (__int64 *)v27;
  do
  {
    v19 = *v17;
    v17 += 2;
    v18 = v19;
    if ( v19 )
    {
      nghttp3_buf_wrap_init(&v22, *(v16 - 1), v18);
      v23 = *((_QWORD *)&v22 + 1);
      nghttp3_typed_buf_init((__int64)v24, (__int64)&v22, 2);
      result = nghttp3_stream_outq_add(a1, v24);
      if ( (_DWORD)result )
        break;
    }
    result = 0;
    v16 = v17;
    --v8;
  }
  while ( v8 );
  return result;
}
