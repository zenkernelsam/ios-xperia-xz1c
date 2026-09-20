// _ngtcp2_rtb_reclaim_on_pto @ 0x100496a2c
__int64 __fastcall ngtcp2_rtb_reclaim_on_pto(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 v8; // x1
  __int64 v9; // x24
  __int64 v10; // x1
  _QWORD *v11; // x0
  __int64 v12; // x23
  __int64 result; // x0
  __int64 v14; // x8
  __int64 v15; // x8
  _QWORD *v16; // [xsp+0h] [xbp-50h] BYREF
  __int64 v17; // [xsp+8h] [xbp-48h]

  v16 = ngtcp2_ksl_end(a1 + 16);
  v17 = v8;
  v9 = a4;
  while ( !ngtcp2_ksl_it_begin(&v16) && v9 )
  {
    v11 = ngtcp2_ksl_it_prev(&v16, v10);
    v12 = v16[v17 + 2];
    if ( (*(_WORD *)(v12 + 112) & 0x1A) == 2 )
    {
      if ( !*(_QWORD *)(v12 + 24) )
        sub_10052BE08(v11);
      result = sub_100496B3C(a1, 0, a2, a3, v16[v17 + 2]);
      if ( result < 0 )
        return result;
      *(_WORD *)(v12 + 112) |= 8u;
      v14 = *(_QWORD *)(a1 + 200);
      if ( !v14 )
        sub_10052BDE0();
      *(_QWORD *)(a1 + 200) = v14 - 1;
      if ( (*(_WORD *)(v12 + 112) & 0x100) != 0 )
      {
        *(_WORD *)(v12 + 112) &= ~0x100u;
        v15 = *(_QWORD *)(a1 + 208);
        if ( !v15 )
          sub_10052BDB8();
        *(_QWORD *)(a1 + 208) = v15 - 1;
      }
      v9 -= result != 0;
    }
  }
  return a4 - v9;
}
