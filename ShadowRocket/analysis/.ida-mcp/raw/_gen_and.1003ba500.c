// _gen_and @ 0x1003ba500
__int64 __fastcall gen_and(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 v8; // x0
  __int64 v9; // x1
  __int64 v10; // x23
  __int64 v11; // x24
  __int64 v12; // x0
  __int64 v13; // x1
  __int64 v14; // x21
  __int64 v15; // x22
  double v16; // d0
  __int64 v17; // x0
  __int64 v18; // x1
  double v19; // d0
  __int64 v20; // x0
  __int64 v21; // x19
  __int64 v22; // x1
  __int64 v23; // x20
  __int64 v24; // x0
  __int64 v25; // x1
  __int64 v26; // x0
  __int64 v27; // x1
  __int64 v28; // x0
  __int64 v29; // x1
  __int64 v30; // x19
  __int64 v31; // x20
  double v32; // d0
  __int64 v33; // x0
  __int64 v34; // x21
  __int64 v35; // x1
  __int64 v36; // x22
  __int64 v37; // x0
  __int64 v38; // x1
  __int64 v39; // x0
  __int64 v40; // x1
  __int64 v41; // x0
  __int64 v42; // x1
  __int64 v44; // [xsp+0h] [xbp-40h] BYREF
  __int64 v45; // [xsp+8h] [xbp-38h]

  gen_op_simple(1u);
  v44 = v8;
  v45 = v9;
  block_append(&v44, a1, a2);
  v10 = v44;
  v11 = v45;
  gen_op_simple(5u);
  v44 = v12;
  v45 = v13;
  block_append(&v44, a3, a4);
  v14 = v44;
  v15 = v45;
  v17 = jv_true(v16);
  v19 = gen_const(v17, v18);
  v21 = v20;
  v23 = v22;
  v24 = jv_false(v19);
  gen_const(v24, v25);
  v28 = gen_condbranch(v21, v23, v26, v27);
  v44 = v14;
  v45 = v15;
  block_append(&v44, v28, v29);
  v30 = v44;
  v31 = v45;
  v32 = gen_op_simple(5u);
  v34 = v33;
  v36 = v35;
  v37 = jv_false(v32);
  gen_const(v37, v38);
  v44 = v34;
  v45 = v36;
  block_append(&v44, v39, v40);
  v41 = gen_condbranch(v30, v31, v44, v45);
  v44 = v10;
  v45 = v11;
  block_append(&v44, v41, v42);
  return v44;
}
