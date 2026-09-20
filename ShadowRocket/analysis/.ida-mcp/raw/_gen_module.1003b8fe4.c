// _gen_module @ 0x1003b8fe4
__int64 __fastcall gen_module(__int64 a1, __int64 a2)
{
  _QWORD *v3; // x19
  __int64 v4; // x20
  __int64 v5; // x0
  __int64 v6; // x1
  __int64 v7; // x21
  __int64 v8; // x1
  __int64 v9; // x22
  __int64 v10; // x0
  __int64 v11; // x1
  __int64 v12; // x1
  _QWORD *v13; // x21

  if ( !a1
    || (v3 = (_QWORD *)a1, a1 != a2)
    || (*(_DWORD *)(a1 + 16) | 4) != 4
    || (unsigned int)block_const_kind(a1, a2) != 7 )
  {
    sub_1005228B0();
  }
  v4 = jv_mem_alloc(160);
  *(_QWORD *)v4 = 0;
  *(_QWORD *)(v4 + 8) = 0;
  *(_DWORD *)(v4 + 16) = 38;
  *(_DWORD *)(v4 + 152) = -1;
  *(_QWORD *)(v4 + 88) = 0;
  *(_QWORD *)(v4 + 96) = 0;
  *(_QWORD *)(v4 + 104) = -1;
  *(_OWORD *)(v4 + 112) = 0u;
  *(_OWORD *)(v4 + 128) = 0u;
  *(_QWORD *)(v4 + 72) = -1;
  *(_QWORD *)(v4 + 80) = 0;
  *(_QWORD *)(v4 + 64) = 0;
  v5 = block_const((__int64)v3, a2);
  *(_QWORD *)(v4 + 40) = v5;
  *(_QWORD *)(v4 + 48) = v6;
  if ( (unsigned int)jv_get_kind(v5, v6) != 7 )
  {
    v7 = jv_object();
    v9 = v8;
    v10 = jv_string("metadata");
    *(_QWORD *)(v4 + 40) = jv_object_set(v7, v9, v10, v11, *(_QWORD *)(v4 + 40), *(_QWORD *)(v4 + 48));
    *(_QWORD *)(v4 + 48) = v12;
  }
  do
  {
    v13 = (_QWORD *)*v3;
    sub_1003B8DC4(v3);
    v3 = v13;
  }
  while ( v13 );
  return v4;
}
