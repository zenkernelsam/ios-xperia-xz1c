// _ngtcp2_conn_tls_early_data_rejected @ 0x10047cba8
__int64 __fastcall ngtcp2_conn_tls_early_data_rejected(__int64 a1)
{
  int v1; // w8
  __int64 v3; // x8
  __int64 v4; // x8
  __int64 v5; // x8
  bool v6; // zf
  _BOOL8 v7; // x8
  __int64 v8; // x9
  _QWORD *v9; // x0
  __int64 (__fastcall *v10)(__int64, _QWORD); // x2

  v1 = *(_DWORD *)(a1 + 9984);
  if ( (v1 & 0x20) == 0 )
  {
    *(_DWORD *)(a1 + 9984) = v1 | 0x20;
    ngtcp2_rtb_remove_early_data(a1 + 2032, a1 + 8216);
    ngtcp2_map_each(a1 + 8160, sub_100486398, a1);
    ngtcp2_map_clear(a1 + 8160);
    *(_QWORD *)(a1 + 5952) = 0;
    *(_QWORD *)(a1 + 5968) = -1;
    v3 = *(_QWORD *)(a1 + 7152);
    *(_QWORD *)(a1 + 6048) = v3;
    *(_QWORD *)(a1 + 6032) = v3;
    v4 = *(_QWORD *)(a1 + 7160);
    *(_QWORD *)(a1 + 7472) = v4;
    *(_QWORD *)(a1 + 7464) = v4;
    v5 = *(_QWORD *)(a1 + 7168);
    *(_QWORD *)(a1 + 7624) = v5;
    *(_QWORD *)(a1 + 7616) = v5;
    LODWORD(v5) = *(_DWORD *)(a1 + 9992);
    v6 = (_DWORD)v5 == 0;
    v7 = (_DWORD)v5 != 0;
    v8 = 2;
    if ( !v6 )
      v8 = 3;
    *(_QWORD *)(a1 + 7288) = v7;
    *(_QWORD *)(a1 + 7304) = v8;
    while ( 1 )
    {
      v9 = *(_QWORD **)(a1 + 744);
      if ( !v9 )
        break;
      *(_QWORD *)(a1 + 744) = *v9;
      ngtcp2_frame_chain_objalloc_del(v9, a1, *(_QWORD *)(a1 + 9920));
    }
    v10 = *(__int64 (__fastcall **)(__int64, _QWORD))(a1 + 512);
    if ( v10 )
      return v10(a1, *(_QWORD *)(a1 + 9968));
    if ( *(_QWORD *)(a1 + 6576) )
      sub_1004767CC(a1);
  }
  return 0;
}
