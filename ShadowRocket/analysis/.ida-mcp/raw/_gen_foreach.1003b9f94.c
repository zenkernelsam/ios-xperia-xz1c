// _gen_foreach @ 0x1003b9f94
__int64 __fastcall gen_foreach(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        __int64 a10)
{
  __int64 v16; // x23
  __int64 v17; // x1
  __int64 v18; // x24
  __int64 v19; // x0
  __int64 v20; // x1
  __int128 v21; // kr00_16
  __int64 v22; // x0
  __int64 v23; // x1
  __int128 v24; // kr10_16
  __int64 v25; // x1
  __int128 v26; // kr20_16
  __int64 v27; // x0
  __int64 v28; // x1
  __int128 v29; // kr30_16
  __int64 v30; // x0
  __int64 v31; // x1
  __int64 v32; // x0
  __int64 v33; // x1
  __int128 v37; // [xsp+10h] [xbp-60h] BYREF

  v16 = gen_op_var_fresh(8u, "foreach");
  v18 = v17;
  gen_op_simple(1u);
  *(_QWORD *)&v37 = v19;
  *((_QWORD *)&v37 + 1) = v20;
  block_append(&v37, a5, a6);
  block_append(&v37, v16, v18);
  v21 = v37;
  gen_op_simple(1u);
  v37 = v21;
  block_append(&v37, v22, v23);
  block_append(&v37, a1, a2);
  v24 = v37;
  *(_QWORD *)&v37 = gen_op_bound(6u, v16, v18);
  *((_QWORD *)&v37 + 1) = v25;
  block_append(&v37, a7, a8);
  v26 = v37;
  gen_op_simple(1u);
  v37 = v26;
  block_append(&v37, v27, v28);
  v29 = v37;
  v30 = gen_op_bound(8u, v16, v18);
  v37 = v29;
  block_append(&v37, v30, v31);
  block_append(&v37, a9, a10);
  v32 = sub_1003B9C98(a3, a4, v37, *((_QWORD *)&v37 + 1));
  v37 = v24;
  block_append(&v37, v32, v33);
  return v37;
}
