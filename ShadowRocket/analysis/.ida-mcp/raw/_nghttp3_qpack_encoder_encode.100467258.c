// _nghttp3_qpack_encoder_encode @ 0x100467258
__int64 __fastcall nghttp3_qpack_encoder_encode(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        unsigned __int64 a5,
        __int64 a6,
        __int64 a7)
{
  __int64 v9; // x28
  __int64 v15; // x0
  __int64 v17; // x27
  __int64 v18; // x0
  __int64 *v19; // x28
  unsigned __int64 v20; // x20
  _BOOL8 v21; // x20
  unsigned __int64 v22; // x20
  unsigned __int64 v23; // x22
  __int64 v24; // x20
  __int64 *v25; // x25
  __int64 v26; // x23
  unsigned __int64 max_cnt; // x21
  unsigned __int64 v28; // x24
  __int64 v29; // x0
  int v30; // w0
  _QWORD *v31; // x0
  __int64 v32; // x24
  __int64 v33; // x0
  unsigned __int64 v34; // x20
  __int64 v35; // x1
  __int64 v36; // x0
  __int64 v37; // x9
  __int64 v38; // [xsp+8h] [xbp-78h] BYREF
  unsigned __int64 v39; // [xsp+10h] [xbp-70h] BYREF
  __int64 *v40; // [xsp+18h] [xbp-68h] BYREF
  _QWORD v41[2]; // [xsp+20h] [xbp-60h] BYREF

  v38 = -1;
  v39 = 0;
  if ( (a5 & 0x8000000000000000LL) != 0 )
    sub_100526B60();
  if ( a5 >> 62 )
    sub_100526B38();
  if ( *(_BYTE *)(a1 + 104) )
    return 4294967188LL;
  v15 = nghttp3_qpack_encoder_process_dtable_update(a1, a4);
  if ( (_DWORD)v15 )
    goto LABEL_6;
  v17 = *(_QWORD *)(a1 + 96);
  v18 = nghttp3_map_find((_QWORD *)(a1 + 624), a5);
  v19 = (__int64 *)v18;
  if ( v18 )
  {
    v20 = *(_QWORD *)(a1 + 848);
    if ( v20 < nghttp3_qpack_stream_get_max_cnt(v18) )
    {
      v21 = 1;
      if ( a7 )
        goto LABEL_14;
      goto LABEL_12;
    }
  }
  v22 = *(_QWORD *)(a1 + 88);
  v21 = v22 > nghttp3_ksl_len(a1 + 680);
  if ( !a7 )
  {
LABEL_12:
    nghttp3_qpack_encoder_write_field_section_prefix(a1, a2, 0, v17);
    v9 = 0;
    *(_QWORD *)(a1 + 1016) = 0;
    return v9;
  }
  do
  {
LABEL_14:
    v15 = nghttp3_qpack_encoder_encode_nv(a1, &v39, &v38, a3, a4, a6, v17, v21);
    if ( (_DWORD)v15 )
      goto LABEL_6;
    a6 += 40;
    --a7;
  }
  while ( a7 );
  v23 = v39;
  nghttp3_qpack_encoder_write_field_section_prefix(a1, a2, v39, v17);
  *(_QWORD *)(a1 + 1016) = 0;
  if ( !v23 )
    return 0;
  v25 = v19;
  v24 = v38;
  v40 = v19;
  v26 = *(_QWORD *)(a1 + 48);
  if ( v19 )
  {
    max_cnt = nghttp3_qpack_stream_get_max_cnt(v19);
    v28 = *(_QWORD *)(a1 + 848);
    if ( v28 < nghttp3_qpack_stream_get_max_cnt(v19) && max_cnt < v23 )
      nghttp3_qpack_encoder_unblock_stream(a1, v19);
  }
  else
  {
    v29 = nghttp3_qpack_stream_new(&v40, a5, v26);
    if ( (_DWORD)v29 )
    {
      v9 = v29;
      if ( (_DWORD)v29 != -901 )
        sub_100526B10();
      goto LABEL_7;
    }
    v25 = v40;
    v30 = nghttp3_map_insert((_QWORD *)(a1 + 624), *v40, (__int64)v40);
    if ( v30 )
    {
      if ( v30 != -901 )
        sub_100526AE8();
      nghttp3_qpack_stream_del(v25, v26);
      goto LABEL_37;
    }
    max_cnt = 0;
  }
  v31 = (_QWORD *)nghttp3_mem_malloc(v26, 32);
  if ( !v31 )
  {
LABEL_37:
    v9 = 4294966395LL;
    goto LABEL_7;
  }
  v32 = (__int64)v31;
  *v31 = -1;
  v31[1] = -1;
  v31[2] = v23;
  v31[3] = v24;
  v33 = nghttp3_qpack_stream_add_ref(v25, v31);
  if ( (_DWORD)v33 )
  {
    v9 = v33;
    nghttp3_mem_free(v26, v32);
    goto LABEL_7;
  }
  if ( max_cnt < v23 )
  {
    v34 = *(_QWORD *)(a1 + 848);
    if ( v34 < nghttp3_qpack_stream_get_max_cnt(v25) )
    {
      v36 = nghttp3_pq_top(v25 + 7, v35);
      v37 = *v25;
      v41[0] = *(_QWORD *)(v36 + 16);
      v41[1] = v37;
      v15 = nghttp3_ksl_insert(a1 + 680, 0, v41, (__int64)v25);
      if ( (_DWORD)v15 )
      {
LABEL_6:
        v9 = v15;
LABEL_7:
        *(_BYTE *)(a1 + 104) = 1;
        return v9;
      }
    }
  }
  v9 = nghttp3_pq_push((__int64 *)(a1 + 808), (unsigned __int64 *)(v32 + 8));
  if ( (_DWORD)v9 )
    goto LABEL_7;
  return v9;
}
