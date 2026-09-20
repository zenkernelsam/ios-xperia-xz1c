// _gen_both @ 0x1003b952c
__int64 __fastcall gen_both(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 v8; // x0
  __int64 v9; // x23
  __int64 v10; // x1
  __int64 v11; // x24
  __int64 v12; // x0
  __int64 v13; // x1
  __int64 v14; // x19
  __int64 v16; // [xsp+0h] [xbp-40h] BYREF
  __int64 v17; // [xsp+8h] [xbp-38h]

  gen_op_targetlater(0x11u);
  v9 = v8;
  v11 = v10;
  gen_op_target(0xEu, v8, v10);
  v16 = v12;
  v17 = v13;
  block_append(&v16, a1, a2);
  block_append(&v16, v9, v11);
  block_append(&v16, a3, a4);
  v14 = v16;
  inst_set_target(v9, v11, v16, v17);
  return v14;
}
