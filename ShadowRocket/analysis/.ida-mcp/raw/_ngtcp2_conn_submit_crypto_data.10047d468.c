// _ngtcp2_conn_submit_crypto_data @ 0x10047d468
__int64 __fastcall ngtcp2_conn_submit_crypto_data(_QWORD *a1, int a2, __int64 a3, unsigned __int64 a4)
{
  _QWORD *v7; // x25
  __int64 v8; // x23
  _QWORD *v9; // x8
  _QWORD *v10; // x22
  _QWORD *v11; // x9
  __int64 v12; // x8
  __int64 v13; // x1
  __int64 v14; // x0
  __int64 v15; // x24
  __int64 v16; // x8
  _QWORD *v17; // x8
  __int64 v19; // [xsp+8h] [xbp-48h] BYREF

  if ( !a4 )
    return 0;
  if ( a2 == 2 )
  {
    v7 = a1 + 90;
  }
  else if ( a2 == 1 )
  {
    v7 = (_QWORD *)a1[89];
    if ( !v7 )
      sub_100529770();
  }
  else
  {
    if ( a2 )
      return 4294967095LL;
    v7 = (_QWORD *)a1[88];
    if ( !v7 )
      sub_100529798();
  }
  v10 = v7 + 31;
  v9 = (_QWORD *)v7[31];
  if ( !v9 )
    goto LABEL_16;
  do
  {
    v11 = v10;
    v10 = v9;
    v9 = (_QWORD *)*v9;
  }
  while ( v9 );
  if ( v10[2] - v10[4] >= a4 )
    v10 = v11;
  v12 = *v10;
  if ( !*v10 )
  {
LABEL_16:
    if ( a4 <= 0x400 )
      v13 = 1024;
    else
      v13 = a4;
    v14 = ngtcp2_buf_chain_new(v10, v13, a1[1240]);
    if ( (_DWORD)v14 )
      return v14;
    v12 = *v10;
  }
  v15 = *(_QWORD *)(v12 + 32);
  *(_QWORD *)(*v10 + 32LL) = ngtcp2_cpymem(v15, a3, a4);
  v14 = ngtcp2_frame_chain_stream_datacnt_objalloc_new(&v19, 1, a1, a1[1240]);
  if ( (_DWORD)v14 )
    return v14;
  v16 = v19;
  *(_QWORD *)(v19 + 24) = 6;
  *(_BYTE *)(v16 + 32) = 0;
  *(_DWORD *)(v16 + 36) = 0;
  *(_QWORD *)(v16 + 40) = 0;
  *(_QWORD *)(v16 + 48) = v7[28];
  *(_QWORD *)(v16 + 56) = 1;
  v17 = *(_QWORD **)(v16 + 64);
  *v17 = v15;
  v17[1] = a4;
  v8 = ngtcp2_strm_streamfrq_push(v7 + 34, v19);
  if ( (_DWORD)v8 )
  {
    ngtcp2_frame_chain_objalloc_del(v19, a1, a1[1240]);
  }
  else
  {
    v7[40] += a4;
    v7[28] += a4;
  }
  return v8;
}
