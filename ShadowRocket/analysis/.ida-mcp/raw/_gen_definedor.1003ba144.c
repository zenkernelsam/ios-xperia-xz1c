// _gen_definedor @ 0x1003ba144
__int64 __fastcall gen_definedor(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 v6; // x21
  __int64 v7; // x1
  __int64 v8; // x22
  double v9; // d0
  __int64 v10; // x0
  __int64 v11; // x25
  __int64 v12; // x1
  __int64 v13; // x26
  __int64 v14; // x0
  __int64 v15; // x1
  __int64 v16; // x0
  __int64 v17; // x1
  __int128 v18; // kr00_16
  __int64 v19; // x0
  __int64 v20; // x25
  __int64 v21; // x1
  __int64 v22; // x26
  __int64 v23; // x0
  __int64 v24; // x27
  __int64 v25; // x1
  __int64 v26; // x28
  __int64 v27; // x0
  __int64 v28; // x1
  __int128 v29; // kr10_16
  __int64 v30; // x0
  __int64 v31; // x1
  __int128 v32; // kr20_16
  __int64 v33; // x0
  __int64 v34; // x1
  __int128 v35; // kr30_16
  __int64 v36; // x0
  __int64 v37; // x25
  __int64 v38; // x1
  __int64 v39; // x26
  double v40; // d0
  __int64 v41; // x0
  __int64 v42; // x27
  __int64 v43; // x1
  __int64 v44; // x28
  __int64 v45; // x0
  __int64 v46; // x1
  __int64 v47; // x0
  __int64 v48; // x1
  __int128 v49; // kr40_16
  __int64 v50; // x0
  __int64 v51; // x1
  __int128 v52; // kr50_16
  __int64 v53; // x0
  __int64 v54; // x1
  __int128 v55; // kr60_16
  __int64 v56; // x0
  __int64 v57; // x1
  __int128 v58; // kr70_16
  __int64 v59; // x0
  __int64 v60; // x1
  __int128 v64; // [xsp+10h] [xbp-60h] BYREF

  v6 = gen_op_var_fresh(8u, "found");
  v8 = v7;
  v9 = gen_op_simple(1u);
  v11 = v10;
  v13 = v12;
  v14 = jv_false(v9);
  gen_const(v14, v15);
  *(_QWORD *)&v64 = v11;
  *((_QWORD *)&v64 + 1) = v13;
  block_append(&v64, v16, v17);
  block_append(&v64, v6, v8);
  v18 = v64;
  gen_op_simple(0x13u);
  v20 = v19;
  v22 = v21;
  gen_op_simple(1u);
  v24 = v23;
  v26 = v25;
  v27 = gen_op_bound(6u, v6, v8);
  *(_QWORD *)&v64 = v24;
  *((_QWORD *)&v64 + 1) = v26;
  block_append(&v64, v27, v28);
  v29 = v64;
  gen_op_target(0x12u, v20, v22);
  v64 = v29;
  block_append(&v64, v30, v31);
  block_append(&v64, v20, v22);
  v32 = v64;
  gen_op_simple(5u);
  v64 = v32;
  block_append(&v64, v33, v34);
  block_append(&v64, a3, a4);
  v35 = v64;
  gen_op_simple(0x13u);
  v37 = v36;
  v39 = v38;
  v40 = gen_op_simple(1u);
  v42 = v41;
  v44 = v43;
  v45 = jv_true(v40);
  gen_const(v45, v46);
  *(_QWORD *)&v64 = v42;
  *((_QWORD *)&v64 + 1) = v44;
  block_append(&v64, v47, v48);
  v49 = v64;
  v50 = gen_op_bound(8u, v6, v8);
  v64 = v49;
  block_append(&v64, v50, v51);
  v52 = v64;
  gen_op_target(0x11u, v35, *((__int64 *)&v35 + 1));
  v64 = v52;
  block_append(&v64, v53, v54);
  v55 = v64;
  gen_op_target(0xEu, v37, v39);
  v64 = v18;
  block_append(&v64, v56, v57);
  block_append(&v64, a1, a2);
  v58 = v64;
  gen_op_target(0x12u, v55, *((__int64 *)&v55 + 1));
  v64 = v58;
  block_append(&v64, v59, v60);
  block_append(&v64, v55, *((__int64 *)&v55 + 1));
  block_append(&v64, v37, v39);
  block_append(&v64, v35, *((__int64 *)&v35 + 1));
  return v64;
}
