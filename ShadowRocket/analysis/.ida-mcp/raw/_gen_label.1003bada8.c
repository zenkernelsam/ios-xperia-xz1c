// _gen_label @ 0x1003bada8
__int64 *__fastcall gen_label(const char *a1, __int64 a2, __int64 a3)
{
  __int64 *v5; // x23
  __int64 v6; // x1
  __int64 v7; // x24
  __int64 v8; // x0
  __int64 v9; // x1
  __int64 v10; // x0
  __int64 v11; // x1
  __int64 v12; // x24
  __int64 v13; // x1
  __int64 v14; // x25
  __int64 v15; // x0
  __int64 v16; // x22
  __int64 v17; // x1
  __int64 v18; // x23
  __int64 *v19; // x0
  __int64 *v20; // x26
  __int64 v21; // x1
  __int64 v22; // x27
  __int64 v23; // x0
  __int64 v24; // x28
  __int64 v25; // x1
  __int64 v26; // x20
  __int64 v27; // x0
  __int64 v28; // x1
  unsigned __int64 v29; // x0
  unsigned __int64 v30; // x1
  __int64 v31; // x0
  __int64 v32; // x1
  __int64 *v33; // x20
  __int64 v34; // x21
  __int64 *v35; // x0
  __int64 v36; // x1
  __int64 *v37; // x24
  __int64 v38; // x25
  __int64 *v39; // x19
  __int64 v40; // x1
  __int64 v41; // x22
  __int64 *v42; // x23
  __int64 *v43; // x1
  __int64 v44; // x2
  __int64 *v47; // [xsp+10h] [xbp-60h] BYREF
  __int64 v48; // [xsp+18h] [xbp-58h]

  v5 = (__int64 *)gen_function("@lambda", 0, 0, 0, 0);
  v7 = v6;
  v8 = gen_op_unbound(6u, a1);
  v10 = gen_function("@lambda", 0, 0, v8, v9);
  v47 = v5;
  v48 = v7;
  block_append(&v47, v10, v11);
  v12 = gen_call("_equal", v47, v48);
  v14 = v13;
  gen_op_simple(0x27u);
  v16 = v15;
  v18 = v17;
  gen_op_simple(5u);
  v20 = v19;
  v22 = v21;
  gen_op_simple(0x13u);
  v24 = v23;
  v26 = v25;
  v27 = gen_op_unbound(0x1Cu, "error");
  *(_DWORD *)(v27 + 108) = 0;
  *(_QWORD *)(v27 + 128) = 0;
  *(_QWORD *)(v27 + 136) = 0;
  v29 = gen_cond(v12, v14, v24, v26, v27, v28);
  v31 = gen_try(a2, a3, v29, v30);
  v47 = v20;
  v48 = v22;
  block_append(&v47, v31, v32);
  v33 = v47;
  v34 = v48;
  gen_op_simple(1u);
  v47 = v35;
  v48 = v36;
  block_append(&v47, v16, v18);
  v37 = v47;
  v38 = v48;
  v39 = (__int64 *)gen_op_unbound(8u, a1);
  v41 = v40;
  if ( !(unsigned int)block_has_only_binders(v39, v40, 2052) )
    sub_1005229F0();
  if ( v39 )
  {
    v42 = v39;
    do
    {
      sub_1003BB900(&v47, v42, v42, v33, v34, 3076, 0);
      v42 = (__int64 *)*v42;
    }
    while ( v42 );
  }
  v47 = v39;
  v48 = v41;
  block_append(&v47, (__int64)v33, v34);
  v43 = v47;
  v44 = v48;
  v47 = v37;
  v48 = v38;
  block_append(&v47, (__int64)v43, v44);
  return v47;
}
