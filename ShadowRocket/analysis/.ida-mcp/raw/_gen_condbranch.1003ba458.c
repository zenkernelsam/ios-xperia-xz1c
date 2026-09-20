// _gen_condbranch @ 0x1003ba458
__int64 __fastcall gen_condbranch(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 v8; // x0
  __int64 v9; // x1
  __int128 v10; // kr00_16
  __int64 v11; // x0
  __int64 v12; // x1
  __int128 v14; // [xsp+0h] [xbp-30h] BYREF

  gen_op_target(0x11u, a3, a4);
  *(_QWORD *)&v14 = a1;
  *((_QWORD *)&v14 + 1) = a2;
  block_append(&v14, v8, v9);
  v10 = v14;
  gen_op_target(0x12u, v14, *((__int64 *)&v14 + 1));
  *(_QWORD *)&v14 = v11;
  *((_QWORD *)&v14 + 1) = v12;
  block_append(&v14, v10, *((__int64 *)&v10 + 1));
  block_append(&v14, a3, a4);
  return v14;
}
