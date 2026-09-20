// _gen_or @ 0x1003ba630
__int64 __fastcall gen_or(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 v8; // x0
  __int64 v9; // x1
  __int64 v10; // x23
  __int64 v11; // x24
  double v12; // d0
  __int64 v13; // x0
  __int64 v14; // x19
  __int64 v15; // x1
  __int64 v16; // x20
  __int64 v17; // x0
  __int64 v18; // x1
  __int64 v19; // x0
  __int64 v20; // x1
  __int64 v21; // x19
  __int64 v22; // x20
  __int64 v23; // x0
  __int64 v24; // x1
  __int64 v25; // x25
  __int64 v26; // x26
  double v27; // d0
  __int64 v28; // x0
  __int64 v29; // x1
  double v30; // d0
  __int64 v31; // x0
  __int64 v32; // x21
  __int64 v33; // x1
  __int64 v34; // x22
  __int64 v35; // x0
  __int64 v36; // x1
  __int64 v37; // x0
  __int64 v38; // x1
  __int64 v39; // x0
  __int64 v40; // x1
  __int64 v41; // x0
  __int64 v42; // x1
  __int64 v44; // [xsp+0h] [xbp-50h] BYREF
  __int64 v45; // [xsp+8h] [xbp-48h]

  gen_op_simple(1u);
  v44 = v8;
  v45 = v9;
  block_append(&v44, a1, a2);
  v10 = v44;
  v11 = v45;
  v12 = gen_op_simple(5u);
  v14 = v13;
  v16 = v15;
  v17 = jv_true(v12);
  gen_const(v17, v18);
  v44 = v14;
  v45 = v16;
  block_append(&v44, v19, v20);
  v21 = v44;
  v22 = v45;
  gen_op_simple(5u);
  v44 = v23;
  v45 = v24;
  block_append(&v44, a3, a4);
  v25 = v44;
  v26 = v45;
  v28 = jv_true(v27);
  v30 = gen_const(v28, v29);
  v32 = v31;
  v34 = v33;
  v35 = jv_false(v30);
  gen_const(v35, v36);
  v39 = gen_condbranch(v32, v34, v37, v38);
  v44 = v25;
  v45 = v26;
  block_append(&v44, v39, v40);
  v41 = gen_condbranch(v21, v22, v44, v45);
  v44 = v10;
  v45 = v11;
  block_append(&v44, v41, v42);
  return v44;
}
