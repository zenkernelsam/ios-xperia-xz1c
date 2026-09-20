// _ngtcp2_strm_streamfrq_push @ 0x1004978fc
__int64 __fastcall ngtcp2_strm_streamfrq_push(__int64 a1, _QWORD *a2)
{
  __int64 v2; // x8
  __int64 v6; // x0
  _QWORD *v8; // x0
  __int64 v9; // x21

  v2 = a2[3];
  if ( v2 != 6 && v2 != 8 )
    sub_10052BED0();
  if ( *a2 )
    sub_10052BEA8();
  v6 = *(_QWORD *)(a1 + 40);
  if ( v6 )
  {
    if ( (unsigned __int64)ngtcp2_ksl_len(v6) >> 6 > 0x7C )
      return 4294967068LL;
    v9 = *(_QWORD *)(a1 + 40);
    return ngtcp2_ksl_insert(v9, 0, a2 + 6, (__int64)a2);
  }
  v8 = (_QWORD *)ngtcp2_mem_malloc(*(_QWORD *)(a1 + 168), 128);
  if ( v8 )
  {
    v9 = (__int64)v8;
    ngtcp2_ksl_init(v8, (__int64)sub_100498668, (__int64)ngtcp2_ksl_uint64_less_search, 8u, *(_QWORD *)(a1 + 168));
    *(_QWORD *)(a1 + 40) = v9;
    return ngtcp2_ksl_insert(v9, 0, a2 + 6, (__int64)a2);
  }
  return 4294966795LL;
}
