// _gen_array_matcher @ 0x1003ba974
__int64 __fastcall gen_array_matcher(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  double v8; // d8
  __int64 *v9; // x8
  int v10; // w9
  __int64 v11; // x0
  __int64 v12; // x23
  __int64 v13; // x1
  __int64 v14; // x24
  __int64 v15; // x0
  __int64 v16; // x1
  __int64 v17; // x0
  __int64 v18; // x1
  __int64 v19; // x0
  __int64 v20; // x1
  __int128 v21; // kr00_16
  __int64 v22; // x0
  __int64 v23; // x1
  __int128 v25; // [xsp+0h] [xbp-50h] BYREF

  v8 = 0.0;
  if ( a1 | a2 )
  {
    if ( *(_DWORD *)(a1 + 16) != 1 )
      sub_100522950();
    v9 = *(__int64 **)a1;
    if ( !*(_QWORD *)a1 )
      sub_1005229C8();
    v10 = *((_DWORD *)v9 + 4);
    if ( v10 != 4 )
    {
      if ( v10 != 23 )
        sub_1005229A0();
      v9 = (__int64 *)*v9;
      if ( *((_DWORD *)v9 + 4) )
        sub_100522978();
    }
    v8 = (double)((int)jv_number_value(v9[5], v9[6]) + 1);
  }
  gen_op_simple(1u);
  v12 = v11;
  v14 = v13;
  v15 = jv_number(v8);
  gen_const(v15, v16);
  gen_subexp(v17, v18);
  *(_QWORD *)&v25 = v12;
  *((_QWORD *)&v25 + 1) = v14;
  block_append(&v25, v19, v20);
  v21 = v25;
  gen_op_simple(0xAu);
  v25 = v21;
  block_append(&v25, v22, v23);
  block_append(&v25, a3, a4);
  block_append(&v25, a1, a2);
  return v25;
}
