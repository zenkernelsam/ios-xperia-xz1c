// _gen_try @ 0x1003bac8c
__int64 __fastcall gen_try(__int64 a1, __int64 a2, unsigned __int64 a3, unsigned __int64 a4)
{
  unsigned __int128 v6; // kr00_16
  __int64 v7; // x0
  __int64 v8; // x19
  __int64 v9; // x1
  __int64 v10; // x20
  __int64 v11; // x0
  __int64 v12; // x1
  __int64 v13; // x0
  __int64 v14; // x23
  __int64 v15; // x1
  __int64 v16; // x24
  __int64 v17; // x0
  __int64 v18; // x1
  unsigned __int128 v19; // kr10_16
  __int64 v20; // x0
  __int64 v21; // x1
  unsigned __int128 v23; // [xsp+0h] [xbp-40h] BYREF

  if ( a3 | a4 )
  {
    v6 = __PAIR128__(a4, a3);
  }
  else
  {
    gen_op_simple(1u);
    v8 = v7;
    v10 = v9;
    gen_op_simple(5u);
    *(_QWORD *)&v23 = v8;
    *((_QWORD *)&v23 + 1) = v10;
    block_append(&v23, v11, v12);
    v6 = v23;
  }
  gen_op_target(0x11u, v6, *((__int64 *)&v6 + 1));
  v14 = v13;
  v16 = v15;
  gen_op_target(0xFu, v13, v15);
  *(_QWORD *)&v23 = v17;
  *((_QWORD *)&v23 + 1) = v18;
  block_append(&v23, a1, a2);
  v19 = v23;
  gen_op_simple(0x10u);
  v23 = v19;
  block_append(&v23, v20, v21);
  block_append(&v23, v14, v16);
  block_append(&v23, v6, *((__int64 *)&v6 + 1));
  return v23;
}
