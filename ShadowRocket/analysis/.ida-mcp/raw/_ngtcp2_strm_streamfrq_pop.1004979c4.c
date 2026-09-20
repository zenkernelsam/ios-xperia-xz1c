// _ngtcp2_strm_streamfrq_pop @ 0x1004979c4
__int64 __fastcall ngtcp2_strm_streamfrq_pop(__int64 *a1, __int64 *a2, unsigned __int64 a3)
{
  __int64 v5; // x0
  __int64 v7; // x22
  __int64 v8; // x19
  unsigned __int64 *v9; // x23
  unsigned __int64 v10; // x0
  unsigned __int64 v11; // x24
  __int64 v12; // x0
  unsigned __int64 v14; // x26
  __int64 v15; // x0
  unsigned __int64 v16; // x0
  unsigned __int64 v17; // x1
  unsigned __int64 v18; // x8
  __int64 v19; // x22
  __int64 v20; // x0
  _QWORD *v21; // x22
  __int64 v22; // t1
  unsigned __int64 v23; // x2
  __int64 v24; // x8
  unsigned __int64 v25; // [xsp+0h] [xbp-1070h] BYREF
  __int64 v26; // [xsp+8h] [xbp-1068h] BYREF
  __int64 v27; // [xsp+10h] [xbp-1060h] BYREF
  _OWORD __src[256]; // [xsp+18h] [xbp-1058h] BYREF

  v5 = a1[5];
  if ( !v5 || !ngtcp2_ksl_len(v5) )
    goto LABEL_13;
  v7 = sub_100497DB8(a1, &v27);
  if ( (_DWORD)v7 )
    return v7;
  v8 = v27;
  if ( !v27 )
  {
LABEL_13:
    v7 = 0;
LABEL_14:
    *a2 = 0;
    return v7;
  }
  v9 = (unsigned __int64 *)(v27 + 56);
  v10 = ngtcp2_vec_len(*(_QWORD *)(v27 + 64), *(_QWORD *)(v27 + 56));
  v11 = v10;
  if ( *(_QWORD *)(v8 + 24) == 8 && a3 <= 0xFF && a3 < v10 || !a3 && v10 )
  {
    v12 = ngtcp2_ksl_insert(a1[5], 0, (const void *)(v8 + 48), v8);
    v7 = v12;
    if ( (_DWORD)v12 )
    {
      if ( !ngtcp2_err_is_fatal(v12) )
        sub_10052C038();
LABEL_49:
      ngtcp2_frame_chain_objalloc_del(v8, a1[2], a1[21]);
      return v7;
    }
    goto LABEL_14;
  }
  v14 = a3 - v10;
  if ( a3 < v10 )
  {
    v25 = 0;
    v15 = ngtcp2_vec_split(__src);
    if ( *(_QWORD *)(v8 + 56) )
      sub_10052BFE8(v15);
    sub_10052C010(v15);
  }
  v16 = ngtcp2_vec_copy(__src, *(_QWORD *)(v8 + 64), *(_QWORD *)(v8 + 56));
  v17 = *(_QWORD *)(v8 + 56);
  v25 = v17;
  if ( v14 )
  {
    while ( 1 )
    {
      v16 = ngtcp2_ksl_len(a1[5]);
      if ( !v16 )
        goto LABEL_41;
      v16 = ngtcp2_strm_streamfrq_unacked_offset(a1);
      v18 = *(_QWORD *)(v8 + 48) + v11;
      if ( v16 != v18 )
        break;
      v16 = sub_100497DB8(a1, &v26);
      if ( (_DWORD)v16 )
      {
        v7 = v16;
        if ( !ngtcp2_err_is_fatal(v16) )
          sub_10052BF20();
        goto LABEL_49;
      }
      v19 = v26;
      if ( !v26 )
        goto LABEL_41;
      if ( *(_DWORD *)(v26 + 36) && !*(_QWORD *)(v26 + 56) )
      {
        *(_DWORD *)(v8 + 36) = 1;
        v16 = ngtcp2_frame_chain_objalloc_del(v19, a1[2], a1[21]);
        goto LABEL_41;
      }
      v20 = ngtcp2_vec_merge((int)__src, (int)&v25, *(void **)(v26 + 64));
      if ( !v20 )
      {
        v16 = ngtcp2_ksl_insert(a1[5], 0, (const void *)(v19 + 48), v26);
        if ( !(_DWORD)v16 )
          goto LABEL_41;
        v7 = v16;
        if ( !ngtcp2_err_is_fatal(v16) )
          sub_10052BF48();
        goto LABEL_30;
      }
      if ( *(_QWORD *)(v19 + 56) )
      {
        v22 = *(_QWORD *)(v19 + 48);
        v21 = (_QWORD *)(v19 + 48);
        *v21 = v22 + v20;
        v16 = ngtcp2_ksl_insert(a1[5], 0, v21, v26);
        if ( !(_DWORD)v16 )
          goto LABEL_41;
        v7 = v16;
LABEL_30:
        ngtcp2_frame_chain_objalloc_del(v26, a1[2], a1[21]);
        goto LABEL_49;
      }
      v14 -= v20;
      v11 += v20;
      *(_DWORD *)(v8 + 36) = *(_DWORD *)(v19 + 36);
      v16 = ngtcp2_frame_chain_objalloc_del(v26, a1[2], a1[21]);
      if ( !v14 )
        goto LABEL_41;
    }
    if ( v18 >= v16 )
      sub_10052BEF8();
LABEL_41:
    v17 = v25;
  }
  if ( v17 != *v9 )
  {
    if ( v17 <= *v9 )
      sub_10052BF70(v16);
    v7 = ngtcp2_frame_chain_stream_datacnt_objalloc_new((__int64)&v26, v17, (_QWORD *)a1[2], a1[21]);
    if ( !(_DWORD)v7 )
    {
      v23 = v25;
      v24 = v26;
      *(_QWORD *)(v26 + 24) = *(_QWORD *)(v8 + 24);
      *(_BYTE *)(v24 + 32) = *(_BYTE *)(v8 + 32);
      *(_DWORD *)(v24 + 36) = *(_DWORD *)(v8 + 36);
      *(_OWORD *)(v24 + 40) = *(_OWORD *)(v8 + 40);
      *(_QWORD *)(v24 + 56) = v23;
      ngtcp2_vec_copy(*(_QWORD *)(v24 + 64), __src, v23);
      ngtcp2_frame_chain_objalloc_del(v8, a1[2], a1[21]);
      *a2 = v26;
      return v7;
    }
    goto LABEL_49;
  }
  if ( v17 )
    *(_OWORD *)(*(_QWORD *)(v8 + 64) + 16 * v17 - 16) = __src[v17 - 1];
  v7 = 0;
  *a2 = v8;
  return v7;
}
