// _ngtcp2_strm_streamfrq_top @ 0x1004982ac
__int64 __fastcall ngtcp2_strm_streamfrq_top(__int64 a1)
{
  __int64 v2; // x0
  _QWORD *v3; // x0
  __int64 v4; // x1

  v2 = *(_QWORD *)(a1 + 40);
  if ( !v2 )
    sub_10052C240();
  if ( !ngtcp2_ksl_len(v2) )
    sub_10052C218();
  v3 = ngtcp2_ksl_begin(*(_QWORD *)(a1 + 40));
  return v3[v4 + 2];
}
