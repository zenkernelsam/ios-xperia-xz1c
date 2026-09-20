// _gen_import_meta @ 0x1003b9264
__int64 __fastcall gen_import_meta(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  _QWORD *v5; // x21
  __int64 v7; // x0
  __int64 v8; // x1
  __int64 v9; // x1
  _QWORD *v10; // x22

  if ( !a1 || a1 != a2 || *(_DWORD *)(a1 + 16) != 37 )
    sub_100522900();
  v5 = (_QWORD *)a3;
  if ( !a3 || a3 != a4 || (*(_DWORD *)(a3 + 16) | 4) != 4 || (unsigned int)block_const_kind(a3, a4) != 7 )
    sub_1005228D8();
  v7 = block_const((__int64)v5, a4);
  *(_QWORD *)(a1 + 40) = jv_object_merge(v7, v8, *(_QWORD *)(a1 + 40), *(_QWORD *)(a1 + 48));
  *(_QWORD *)(a1 + 48) = v9;
  do
  {
    v10 = (_QWORD *)*v5;
    sub_1003B8DC4(v5);
    v5 = v10;
  }
  while ( v10 );
  return a1;
}
