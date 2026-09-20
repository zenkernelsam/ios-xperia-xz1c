// _gen_reduce @ 0x1003b9aa4
__int64 __fastcall gen_reduce(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8)
{
  __int64 v16; // x19
  __int64 v17; // x1
  __int64 v18; // x20
  __int64 v19; // x0
  __int64 v20; // x1
  __int128 v21; // kr00_16
  __int64 v22; // x1
  __int128 v23; // kr10_16
  __int64 v24; // x0
  __int64 v25; // x1
  __int64 v26; // x0
  __int64 v27; // x1
  __int128 v28; // kr20_16
  __int64 v29; // x0
  __int64 v30; // x1
  __int128 v31; // kr30_16
  __int64 v32; // x0
  __int64 v33; // x1
  __int128 v34; // kr40_16
  __int64 v35; // x0
  __int64 v36; // x1
  __int128 v37; // kr50_16
  __int64 v38; // x0
  __int64 v39; // x1
  __int128 v41; // [xsp+0h] [xbp-60h] BYREF

  v16 = gen_op_var_fresh(8u, "reduce");
  v18 = v17;
  gen_op_simple(2u);
  *(_QWORD *)&v41 = v19;
  *((_QWORD *)&v41 + 1) = v20;
  block_append(&v41, a1, a2);
  v21 = v41;
  *(_QWORD *)&v41 = gen_op_bound(6u, v16, v18);
  *((_QWORD *)&v41 + 1) = v22;
  block_append(&v41, a7, a8);
  v23 = v41;
  v24 = gen_op_bound(8u, v16, v18);
  v41 = v23;
  block_append(&v41, v24, v25);
  v26 = sub_1003B9C98(a3, a4, v41, *((_QWORD *)&v41 + 1));
  v41 = v21;
  block_append(&v41, v26, v27);
  v28 = v41;
  gen_op_simple(0x13u);
  v41 = v28;
  block_append(&v41, v29, v30);
  v31 = v41;
  gen_op_simple(1u);
  *(_QWORD *)&v41 = v32;
  *((_QWORD *)&v41 + 1) = v33;
  block_append(&v41, a5, a6);
  block_append(&v41, v16, v18);
  v34 = v41;
  gen_op_target(0xEu, v31, *((__int64 *)&v31 + 1));
  v41 = v34;
  block_append(&v41, v35, v36);
  block_append(&v41, v31, *((__int64 *)&v31 + 1));
  v37 = v41;
  v38 = gen_op_bound(7u, v16, v18);
  v41 = v37;
  block_append(&v41, v38, v39);
  return v41;
}
