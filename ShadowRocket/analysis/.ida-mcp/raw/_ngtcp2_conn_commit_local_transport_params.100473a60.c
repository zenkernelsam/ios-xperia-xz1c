// _ngtcp2_conn_commit_local_transport_params @ 0x100473a60
__int64 __fastcall ngtcp2_conn_commit_local_transport_params(__int64 a1)
{
  __int64 v2; // x20
  __int128 v3; // q1
  __int64 v4; // x0
  __int64 v5; // x21
  __int64 v6; // x0
  __int64 v7; // x22
  __int64 v8; // x8
  __int64 v9; // x8
  __int64 v10; // x8

  v2 = *(_QWORD *)(a1 + 9920);
  if ( ngtcp2_ksl_len(a1 + 5720) != 1 )
    sub_100528168();
  v3 = *(_OWORD *)(a1 + 624);
  *(_OWORD *)(a1 + 7064) = *(_OWORD *)(a1 + 608);
  *(_OWORD *)(a1 + 7080) = v3;
  *(_BYTE *)(a1 + 7227) = 1;
  if ( !*(_QWORD *)(a1 + 608) )
    *(_BYTE *)(a1 + 7229) = 0;
  if ( !*(_DWORD *)(a1 + 9992) || !*(_BYTE *)(a1 + 7229) )
    goto LABEL_11;
  v4 = ngtcp2_mem_malloc(v2, 64);
  if ( !v4 )
    return 4294966795LL;
  v5 = v4;
  ngtcp2_scid_init(v4, 1, a1 + 6936);
  v6 = ngtcp2_ksl_insert(a1 + 5720, 0, v5 + 16, v5);
  if ( !(_DWORD)v6 )
  {
    *(_QWORD *)(a1 + 5888) = 1;
LABEL_11:
    v8 = *(_QWORD *)(a1 + 7152);
    *(_QWORD *)(a1 + 6048) = v8;
    *(_QWORD *)(a1 + 6032) = v8;
    *(_QWORD *)(a1 + 6056) = v8;
    v9 = *(_QWORD *)(a1 + 7160);
    *(_QWORD *)(a1 + 7464) = v9;
    *(_QWORD *)(a1 + 7472) = v9;
    v10 = *(_QWORD *)(a1 + 7168);
    *(_QWORD *)(a1 + 7616) = v10;
    *(_QWORD *)(a1 + 7624) = v10;
    *(_DWORD *)(a1 + 9984) |= 8u;
    ngtcp2_qlog_parameters_set_transport_params(a1 + 8576, a1 + 6936);
    return 0;
  }
  v7 = v6;
  ngtcp2_mem_free(v2, v5);
  return v7;
}
