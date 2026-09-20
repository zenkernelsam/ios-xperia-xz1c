// _ngtcp2_rob_data_at @ 0x100494418
unsigned __int64 __fastcall ngtcp2_rob_data_at(__int64 a1, _QWORD *a2, unsigned __int64 a3)
{
  _DWORD *v6; // x0
  __int64 v7; // x1
  __int64 v8; // x22
  __int64 v9; // x23
  unsigned __int64 v10; // x8
  unsigned __int64 result; // x0
  _QWORD *v12; // x0
  __int64 v13; // x1
  __int64 v14; // x8
  _QWORD *v15; // x10
  unsigned __int64 v16; // x9
  unsigned __int64 v17; // x10
  unsigned __int64 v18; // x8

  v6 = ngtcp2_ksl_begin(a1);
  if ( v7 == v6[70] && !*(_QWORD *)v6 )
    return 0;
  v8 = *((_QWORD *)v6 + 34);
  v9 = v7 * *((unsigned __int16 *)v6 + 142);
  v10 = *(_QWORD *)(v8 + v9);
  result = v10 - a3;
  if ( v10 <= a3 )
    return 0;
  if ( *(_DWORD *)(a1 + 272) )
  {
    *a2 = 0;
  }
  else
  {
    v12 = ngtcp2_ksl_begin(a1 + 128);
    v14 = v12[v13 + 2];
    if ( !v14 )
      sub_10052B7A0();
    v15 = (_QWORD *)(v12[34] + v13 * *((unsigned __int16 *)v12 + 142));
    v16 = a3 - *v15;
    if ( a3 < *v15 )
      sub_10052B778();
    v17 = v15[1];
    if ( v17 <= a3 )
      sub_10052B750();
    *a2 = v14 + v16;
    v18 = *(_QWORD *)(v8 + v9);
    if ( v18 >= v17 )
      v18 = v17;
    return v18 - a3;
  }
  return result;
}
