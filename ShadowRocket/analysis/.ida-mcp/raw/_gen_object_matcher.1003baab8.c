// _gen_object_matcher @ 0x1003baab8
__int64 __fastcall gen_object_matcher(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 v8; // x0
  __int64 v9; // x23
  __int64 v10; // x1
  __int64 v11; // x24
  __int64 v12; // x0
  __int64 v13; // x1
  __int128 v14; // kr00_16
  __int64 v15; // x0
  __int64 v16; // x1
  __int128 v18; // [xsp+0h] [xbp-40h] BYREF

  gen_op_simple(1u);
  v9 = v8;
  v11 = v10;
  gen_subexp(a1, a2);
  *(_QWORD *)&v18 = v9;
  *((_QWORD *)&v18 + 1) = v11;
  block_append(&v18, v12, v13);
  v14 = v18;
  gen_op_simple(0xAu);
  v18 = v14;
  block_append(&v18, v15, v16);
  block_append(&v18, a3, a4);
  return v18;
}
