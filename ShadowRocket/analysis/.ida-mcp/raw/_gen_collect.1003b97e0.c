// _gen_collect @ 0x1003b97e0
void __fastcall gen_collect(__int64 a1, __int64 a2)
{
  __int64 v4; // x22
  __int64 v5; // x1
  __int64 v6; // x21
  int v7; // w23
  int v8; // w25
  __int64 v9; // x24
  int v10; // w8
  __int64 v11; // x8
  __int64 v12; // x8
  __int64 v13; // x0
  __int64 v14; // x0
  __int64 v15; // x1
  __int64 v16; // x1
  int v17; // w23
  __int64 v18; // x0
  _QWORD *v19; // x0
  _QWORD *v20; // x23
  __int64 v21; // x0
  __int64 v22; // x21
  __int64 v23; // x1
  __int64 v24; // x22
  double v25; // d0
  __int64 v26; // x0
  __int64 v27; // x23
  __int64 v28; // x1
  __int64 v29; // x24
  __int64 v30; // x0
  __int64 v31; // x1
  __int64 v32; // x0
  __int64 v33; // x1
  __int128 v34; // kr00_16
  __int64 v35; // x23
  __int64 v36; // x1
  __int64 v37; // x24
  __int64 v38; // x0
  __int64 v39; // x1
  __int128 v40; // kr10_16
  __int64 v41; // x0
  __int64 v42; // x1
  __int128 v43; // kr20_16
  __int64 v44; // x0
  __int64 v45; // x1
  __int128 v46; // [xsp+0h] [xbp-50h] BYREF

  v4 = ((__int64 (*)(void))jv_array)();
  v6 = v5;
  if ( !a1 )
  {
    v17 = 1;
    if ( !a2 )
      goto LABEL_23;
LABEL_22:
    if ( !*(_DWORD *)(a2 + 16) )
      goto LABEL_23;
    goto LABEL_32;
  }
  v7 = 0;
  v8 = 1;
  v9 = a1;
  do
  {
    while ( 1 )
    {
      v10 = *(_DWORD *)(v9 + 16);
      if ( v10 == 14 )
        break;
      if ( v8 && !v10 )
      {
        if ( *(_QWORD *)v9 && *(_DWORD *)(*(_QWORD *)v9 + 16LL) != 17 )
          goto LABEL_32;
        v14 = jv_copy(*(_QWORD *)(v9 + 40), *(_QWORD *)(v9 + 48));
        v4 = jv_array_append(v4, v6, v14, v15);
        v6 = v16;
        v9 = *(_QWORD *)v9;
        v8 = 1;
        if ( !v9 )
          goto LABEL_30;
      }
      else
      {
        if ( v10 == 17 )
        {
          v11 = *(_QWORD *)(v9 + 32);
          if ( v11 )
          {
            if ( !*(_DWORD *)(v11 + 16) )
              goto LABEL_15;
          }
        }
        v8 = 0;
        v9 = *(_QWORD *)v9;
        if ( !v9 )
          goto LABEL_32;
      }
    }
    v12 = *(_QWORD *)(v9 + 32);
    if ( !v12 )
      goto LABEL_32;
    if ( *(_DWORD *)(v12 + 16) != 17 )
      goto LABEL_32;
    v13 = jv_copy(v4, v6);
    if ( (int)jv_array_length(v13) > 0 )
      goto LABEL_32;
    ++v7;
LABEL_15:
    v9 = *(_QWORD *)v9;
  }
  while ( v9 );
  if ( !v8 )
    goto LABEL_32;
LABEL_30:
  v17 = v7 + 1;
  if ( a2 )
    goto LABEL_22;
LABEL_23:
  v18 = jv_copy(v4, v6);
  if ( (unsigned int)jv_array_length(v18) != v17 )
  {
LABEL_32:
    jv_free(v4, v6);
    goto LABEL_33;
  }
  if ( a1 )
  {
    v19 = (_QWORD *)a1;
    do
    {
      v20 = (_QWORD *)*v19;
      sub_1003B8DC4(v19);
      v19 = v20;
    }
    while ( v20 );
  }
  gen_const(v4, v6);
  if ( !v21 )
  {
LABEL_33:
    v22 = gen_op_var_fresh(8u, "collect");
    v24 = v23;
    v25 = gen_op_simple(1u);
    v27 = v26;
    v29 = v28;
    v30 = jv_array(v25);
    gen_const(v30, v31);
    *(_QWORD *)&v46 = v27;
    *((_QWORD *)&v46 + 1) = v29;
    block_append(&v46, v32, v33);
    block_append(&v46, v22, v24);
    v34 = v46;
    v35 = gen_op_bound(0x14u, v22, v24);
    v37 = v36;
    gen_op_simple(0x13u);
    *(_QWORD *)&v46 = v35;
    *((_QWORD *)&v46 + 1) = v37;
    block_append(&v46, v38, v39);
    v40 = v46;
    gen_op_target(0xEu, v46, *((__int64 *)&v46 + 1));
    v46 = v34;
    block_append(&v46, v41, v42);
    block_append(&v46, a1, a2);
    block_append(&v46, v40, *((__int64 *)&v40 + 1));
    v43 = v46;
    v44 = gen_op_bound(7u, v22, v24);
    v46 = v43;
    block_append(&v46, v44, v45);
  }
}
