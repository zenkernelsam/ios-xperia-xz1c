// _gen_cond @ 0x1003bab74
__int64 __fastcall gen_cond(__int64 a1, __int64 a2, __int64 a3, __int64 a4, __int64 a5, __int64 a6)
{
  __int64 v12; // x0
  __int64 v13; // x25
  __int64 v14; // x1
  __int64 v15; // x26
  __int64 v16; // x0
  __int64 v17; // x23
  __int64 v18; // x1
  __int64 v19; // x24
  __int64 v20; // x0
  __int64 v21; // x1
  __int64 v22; // x1
  __int64 v23; // x2
  __int64 v24; // x23
  __int64 v25; // x24
  __int64 v26; // x0
  __int64 v27; // x1
  __int64 v28; // x21
  __int64 v29; // x22
  __int64 v30; // x0
  __int64 v31; // x1
  __int64 v32; // x0
  __int64 v33; // x1
  __int64 v35; // [xsp+0h] [xbp-50h] BYREF
  __int64 v36; // [xsp+8h] [xbp-48h]

  gen_op_simple(1u);
  v13 = v12;
  v15 = v14;
  gen_subexp(a1, a2);
  v17 = v16;
  v19 = v18;
  gen_op_simple(5u);
  v35 = v17;
  v36 = v19;
  block_append(&v35, v20, v21);
  v22 = v35;
  v23 = v36;
  v35 = v13;
  v36 = v15;
  block_append(&v35, v22, v23);
  v24 = v35;
  v25 = v36;
  gen_op_simple(5u);
  v35 = v26;
  v36 = v27;
  block_append(&v35, a3, a4);
  v28 = v35;
  v29 = v36;
  gen_op_simple(5u);
  v35 = v30;
  v36 = v31;
  block_append(&v35, a5, a6);
  v32 = gen_condbranch(v28, v29, v35, v36);
  v35 = v24;
  v36 = v25;
  block_append(&v35, v32, v33);
  return v35;
}
