// _ngtcp2_rtb_reclaim_on_retry @ 0x100496494
__int64 __fastcall ngtcp2_rtb_reclaim_on_retry(__int64 *a1, __int64 a2, __int64 a3, __int64 a4)
{
  _DWORD *v8; // x0
  __int64 v9; // x1
  __int64 v10; // x23
  _QWORD *v11; // x0
  __int16 v12; // w8
  _QWORD *v13; // x24
  _QWORD *v14; // x25
  _QWORD *v15; // x28
  __int64 v16; // x8
  __int64 stream; // x0
  __int64 v18; // x27
  __int64 v19; // x0
  __int64 v20; // x0
  unsigned int (__fastcall *v21)(__int64, _QWORD, _QWORD); // x8
  _QWORD *v22; // x9
  __int64 v23; // x0
  __int64 v24; // x24
  __int64 v25; // x8
  __int64 v26; // x24
  unsigned __int64 v27; // x0
  __int64 v28; // x0
  __int64 v29; // x0
  __int64 v30; // x0
  __int64 v31; // x0
  __int64 v32; // x0
  __int64 v33; // x0
  _BYTE *v34; // x0
  __int64 v35; // x0
  _BYTE *v36; // x0
  __int64 v37; // x8
  __int64 v38; // x24
  __int64 v40; // x26
  _DWORD *v42; // [xsp+10h] [xbp-60h] BYREF
  __int64 i; // [xsp+18h] [xbp-58h]

  v8 = ngtcp2_ksl_begin((__int64)(a1 + 2));
  v42 = v8;
  for ( i = v9; ; v9 = i )
  {
    if ( v9 == v8[70] && !*(_QWORD *)v8 )
      return 0;
    v10 = *(_QWORD *)&v8[2 * v9 + 4];
    sub_100496834(a1, v10, a4);
    v11 = (_QWORD *)ngtcp2_ksl_remove_hint((__int64)(a1 + 2), &v42, (__int64 *)&v42, v10 + 8);
    if ( (_DWORD)v11 )
      sub_10052BB60();
    if ( (*(_WORD *)(v10 + 112) & 0x200) == 0 )
    {
      ngtcp2_log_pkt_lost(
        a1[20],
        *(_QWORD *)(v10 + 8),
        *(_BYTE *)(v10 + 16),
        *(_BYTE *)(v10 + 17),
        *(_QWORD *)(v10 + 32));
      v11 = (_QWORD *)a1[21];
      if ( v11 )
        v11 = ngtcp2_qlog_pkt_lost(v11, v10);
    }
    v12 = *(_WORD *)(v10 + 112);
    if ( (v12 & 1) != 0 )
      sub_10052BB88(v11);
    if ( (v12 & 0x10) != 0 )
      sub_10052BBB0(v11);
    if ( a1[30] )
      sub_10052BBD8(v11);
    if ( a1[31] )
      sub_10052BC00(v11);
    if ( (v12 & 0x80) != 0 )
      sub_10052BC28(v11);
    if ( (v12 & 8) != 0 )
    {
      v25 = a1[20];
      if ( (*(_QWORD *)v25 || *(_QWORD *)(v25 + 8)) && (*(_BYTE *)(v25 + 16) & 8) != 0 )
      {
        v26 = ngtcp2_fmt_write_str(*(_QWORD *)(v25 + 96), "I");
        v27 = ngtcp2_log_timestamp(a1[20]);
        v28 = ngtcp2_fmt_write_uint64w(v26, v27, 8u);
        v29 = ngtcp2_fmt_write_str(v28, " 0x");
        v30 = ngtcp2_fmt_write_str(v29, (char *)(a1[20] + 48));
        v31 = ngtcp2_fmt_write_str(v30, " ");
        v32 = ngtcp2_fmt_write_str(v31, "ldc");
        v33 = ngtcp2_fmt_write_str(v32, " ");
        v34 = (_BYTE *)ngtcp2_fmt_write_str(v33, "pkn=");
        v35 = ngtcp2_fmt_write_int64(v34, *(_QWORD *)(v10 + 8));
        v36 = (_BYTE *)ngtcp2_fmt_write_str(v35, " has already been reclaimed on PTO");
        *v36 = 0;
        v37 = a1[20];
        if ( *(_QWORD *)v37 )
          (*(void (__fastcall **)(_QWORD, _QWORD, _BYTE *))v37)(
            *(_QWORD *)(v37 + 40),
            *(_QWORD *)(v37 + 96),
            &v36[-*(_QWORD *)(v37 + 96)]);
        else
          (*(void (**)(_QWORD, const char *, ...))(v37 + 8))(*(_QWORD *)(v37 + 40), "%s", *(const char **)(v37 + 96));
      }
LABEL_45:
      v38 = a1[1];
      ngtcp2_frame_chain_list_objalloc_del(*(_QWORD **)(v10 + 24), *a1, a1[22]);
      *(_QWORD *)(v10 + 24) = 0;
      ngtcp2_opl_push((_QWORD *)(v38 + 56), (_QWORD *)v10);
      goto LABEL_46;
    }
    if ( (v12 & 2) == 0 && ((v12 & 0x40) == 0 || !*(_QWORD *)(a2 + 464)) )
      goto LABEL_45;
    v14 = (_QWORD *)(v10 + 24);
    v13 = *(_QWORD **)(v10 + 24);
    v15 = (_QWORD *)(v10 + 24);
    if ( !v13 )
    {
LABEL_36:
      v40 = 0;
      *v15 = *(_QWORD *)(a3 + 24);
      *(_QWORD *)(a3 + 24) = *v14;
      *v14 = 0;
      goto LABEL_37;
    }
    v15 = (_QWORD *)(v10 + 24);
    while ( 1 )
    {
      v16 = v13[3];
      if ( (unsigned __int64)(v16 - 48) < 2 )
      {
        v21 = *(unsigned int (__fastcall **)(__int64, _QWORD, _QWORD))(a2 + 464);
        v22 = v13;
        if ( v21 )
        {
          if ( v21(a2, v13[4], *(_QWORD *)(a2 + 9968)) )
          {
            v40 = 4294966794LL;
            goto LABEL_37;
          }
          v22 = (_QWORD *)*v15;
        }
        *v15 = *v22;
LABEL_31:
        ngtcp2_frame_chain_objalloc_del((__int64)v13, *a1, a1[22]);
        goto LABEL_35;
      }
      if ( v16 == 6 )
        break;
      if ( v16 != 8 )
      {
        v15 = v13;
        goto LABEL_35;
      }
      *v15 = *v13;
      *v13 = 0;
      stream = ngtcp2_conn_find_stream(a2);
      if ( !stream )
        goto LABEL_31;
      v18 = stream;
      v19 = ngtcp2_strm_streamfrq_push(stream, v13);
      if ( (_DWORD)v19 )
      {
        v40 = v19;
        goto LABEL_51;
      }
      if ( !(unsigned int)ngtcp2_strm_is_tx_queued(v18) )
      {
        *(_QWORD *)(v18 + 8) = ngtcp2_conn_tx_strmq_first_cycle(a2);
        v20 = ngtcp2_conn_tx_strmq_push(a2, v18);
        if ( (_DWORD)v20 )
        {
          v40 = v20;
          goto LABEL_37;
        }
      }
LABEL_35:
      v13 = (_QWORD *)*v15;
      if ( !*v15 )
        goto LABEL_36;
    }
    *v15 = *v13;
    *v13 = 0;
    v23 = ngtcp2_strm_streamfrq_push(a3 + 272, v13);
    if ( !(_DWORD)v23 )
      goto LABEL_35;
    v40 = v23;
    if ( !ngtcp2_err_is_fatal(v23) )
      sub_10052BC50();
LABEL_51:
    ngtcp2_frame_chain_objalloc_del((__int64)v13, *a1, a1[22]);
LABEL_37:
    v24 = a1[1];
    ngtcp2_frame_chain_list_objalloc_del(*(_QWORD **)(v10 + 24), *a1, a1[22]);
    *(_QWORD *)(v10 + 24) = 0;
    ngtcp2_opl_push((_QWORD *)(v24 + 56), (_QWORD *)v10);
    if ( (_DWORD)v40 )
      break;
LABEL_46:
    v8 = v42;
  }
  return v40;
}
