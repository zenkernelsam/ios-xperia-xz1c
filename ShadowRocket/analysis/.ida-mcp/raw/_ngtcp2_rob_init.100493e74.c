// _ngtcp2_rob_init @ 0x100493e74
__int64 __fastcall ngtcp2_rob_init(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v6; // x22

  ngtcp2_ksl_init((_QWORD *)a1, (__int64)sub_100493F14, (__int64)ngtcp2_ksl_range_search, 0x10u, a3);
  v6 = ngtcp2_ksl_insert(a1, 0, &unk_10066FC80, 0);
  if ( (_DWORD)v6 )
  {
    ngtcp2_ksl_free(a1);
  }
  else
  {
    ngtcp2_ksl_init((_QWORD *)(a1 + 128), (__int64)sub_100493F14, (__int64)ngtcp2_ksl_range_search, 0x10u, a3);
    *(_QWORD *)(a1 + 256) = a3;
    *(_QWORD *)(a1 + 264) = a2;
    *(_DWORD *)(a1 + 272) = 0;
  }
  return v6;
}
