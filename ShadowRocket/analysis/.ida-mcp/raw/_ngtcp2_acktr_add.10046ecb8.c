// _ngtcp2_acktr_add @ 0x10046ecb8
__int64 __fastcall ngtcp2_acktr_add(__int64 a1, __int64 a2, int a3, __int64 a4)
{
  __int64 v8; // x0
  __int64 v9; // x1
  _QWORD *v10; // x23
  __int64 v11; // x0
  __int64 *v12; // x8
  __int64 v13; // x9
  __int64 v14; // x10
  __int64 v15; // x11
  __int64 v16; // x0
  __int64 result; // x0
  __int64 v18; // x1
  __int128 v19; // [xsp+0h] [xbp-70h] BYREF
  __int64 v20; // [xsp+10h] [xbp-60h] BYREF
  __int64 v21; // [xsp+18h] [xbp-58h]
  __int128 v22; // [xsp+20h] [xbp-50h] BYREF
  __int128 v23; // [xsp+30h] [xbp-40h] BYREF

  v20 = a2;
  v21 = 1;
  if ( !ngtcp2_ksl_len(a1 + 560) )
    goto LABEL_17;
  v8 = ngtcp2_ksl_lower_bound(a1 + 560, &v20);
  *(_QWORD *)&v23 = v8;
  *((_QWORD *)&v23 + 1) = v9;
  if ( v9 == *(_DWORD *)(v8 + 280) && !*(_QWORD *)v8 )
  {
    v16 = ngtcp2_ksl_it_prev(&v23);
    v12 = (__int64 *)(*(_QWORD *)(v23 + 272) + *((_QWORD *)&v23 + 1) * *(unsigned __int16 *)(v23 + 284));
    v13 = v12[1];
    if ( *v12 < v13 + a2 )
      sub_100527830(v16);
    if ( *v12 == v13 + a2 )
      goto LABEL_15;
LABEL_17:
    result = ngtcp2_ksl_insert(a1 + 560, 0, &v20, 0);
    if ( (_DWORD)result )
      return result;
    goto LABEL_18;
  }
  v10 = (_QWORD *)(*(_QWORD *)(v8 + 272) + v9 * *(unsigned __int16 *)(v8 + 284));
  if ( *v10 == a2 )
    sub_100527808();
  if ( (unsigned int)ngtcp2_ksl_it_begin(&v23) )
  {
    if ( *v10 + 1LL != a2 )
      goto LABEL_17;
LABEL_12:
    v19 = *(_OWORD *)v10;
    v21 = v10[1] + 1LL;
    ngtcp2_ksl_update_key(a1 + 560, &v19, &v20);
    goto LABEL_18;
  }
  v22 = v23;
  v11 = ngtcp2_ksl_it_prev(&v22);
  v12 = (__int64 *)(*(_QWORD *)(v22 + 272) + *((_QWORD *)&v22 + 1) * *(unsigned __int16 *)(v22 + 284));
  v14 = *v12;
  v13 = v12[1];
  v15 = v13 + a2;
  if ( *v12 < v13 + a2 )
    sub_1005277E0(v11);
  if ( *v10 + 1LL == a2 )
  {
    if ( v14 == v15 )
    {
      v12[1] = v13 + v10[1] + 1;
      v19 = *(_OWORD *)v10;
      ngtcp2_ksl_remove_hint(a1 + 560, 0, &v23, &v19);
      goto LABEL_18;
    }
    goto LABEL_12;
  }
  if ( v14 != v15 )
    goto LABEL_17;
LABEL_15:
  v12[1] = v13 + 1;
LABEL_18:
  if ( a3 )
  {
    *(_WORD *)(a1 + 776) |= 2u;
    if ( *(_QWORD *)(a1 + 696) == -1 )
      *(_QWORD *)(a1 + 696) = a4;
  }
  if ( (unsigned __int64)ngtcp2_ksl_len(a1 + 560) >= 0x22 )
  {
    *(_QWORD *)&v23 = ngtcp2_ksl_end(a1 + 560);
    *((_QWORD *)&v23 + 1) = v18;
    ngtcp2_ksl_it_prev(&v23);
    v19 = *(_OWORD *)(*(_QWORD *)(v23 + 272) + *((_QWORD *)&v23 + 1) * *(unsigned __int16 *)(v23 + 284));
    ngtcp2_ksl_remove_hint(a1 + 560, 0, &v23, &v19);
  }
  result = 0;
  if ( *(_QWORD *)(a1 + 712) < a2 )
  {
    *(_QWORD *)(a1 + 712) = a2;
    *(_QWORD *)(a1 + 720) = a4;
  }
  return result;
}
