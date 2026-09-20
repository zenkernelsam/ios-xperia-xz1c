// _gen_dictpair @ 0x1003b86d4
__int64 __fastcall gen_dictpair(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 v6; // x21
  __int64 v7; // x1
  __int64 v8; // x22
  __int64 v9; // x0
  __int64 v10; // x1
  __int64 v11; // x19
  __int64 v12; // x20
  __int64 v13; // x0
  __int64 v14; // x1
  __int64 v16; // [xsp+0h] [xbp-30h] BYREF
  __int64 v17; // [xsp+8h] [xbp-28h]

  v6 = ((__int64 (*)(void))gen_subexp)();
  v8 = v7;
  v9 = gen_subexp(a3, a4);
  v16 = v6;
  v17 = v8;
  block_append(&v16, v9, v10);
  v11 = v16;
  v12 = v17;
  gen_op_simple(0x15u);
  v16 = v11;
  v17 = v12;
  block_append(&v16, v13, v14);
  return v16;
}
