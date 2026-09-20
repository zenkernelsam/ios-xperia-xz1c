// _gen_subexp @ 0x1003b8794
double __fastcall gen_subexp(__int64 a1, __int64 a2)
{
  _QWORD *v3; // x19
  __int64 v4; // x0
  __int64 v5; // x1
  __int64 v6; // x19
  __int64 v7; // x20
  __int64 v8; // x0
  __int64 v9; // x1
  double result; // d0
  __int64 v11; // x20
  __int64 v12; // x1
  __int64 v13; // x21
  _QWORD *v14; // x22
  __int64 v15; // [xsp+0h] [xbp-30h] BYREF
  __int64 v16; // [xsp+8h] [xbp-28h]

  if ( !(a1 | a2) )
    return gen_op_simple(1u);
  v3 = (_QWORD *)a1;
  if ( a1 && a1 == a2 && !*(_DWORD *)(a1 + 16) )
  {
    v11 = block_const(a1, a2);
    v13 = v12;
    do
    {
      v14 = (_QWORD *)*v3;
      sub_1003B8DC4(v3);
      v3 = v14;
    }
    while ( v14 );
    return gen_op_pushk_under(v11, v13);
  }
  else
  {
    gen_op_simple(0x17u);
    v15 = v4;
    v16 = v5;
    block_append(&v15, v3, a2);
    v6 = v15;
    v7 = v16;
    gen_op_simple(0x18u);
    v15 = v6;
    v16 = v7;
    block_append(&v15, v8, v9);
  }
  return result;
}
