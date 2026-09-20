// _jv_object_merge @ 0x1003c499c
unsigned __int64 __fastcall jv_object_merge(unsigned __int64 a1, __int64 a2, __int64 a3, _QWORD *a4)
{
  unsigned __int8 v7; // w22
  unsigned __int64 v8; // x26
  __int64 v9; // x0
  __int64 v10; // x23
  __int64 v11; // x24
  void *v12; // x1
  void *v13; // x25
  __int64 v14; // x0
  __int64 v15; // x1
  unsigned __int64 v16; // x0
  __int64 v17; // x1

  if ( (a1 & 0xF) != 7 )
    sub_100523E74();
  v7 = a1;
  v8 = a1 >> 8;
  v9 = jv_object_iter(a3, a4);
  if ( (_DWORD)v9 != -2 )
  {
    v10 = v9;
    do
    {
      v11 = jv_object_iter_key(a3, a4, v10);
      v13 = v12;
      v14 = jv_object_iter_value(a3, a4, v10);
      v16 = jv_object_set(v7, a2, v11, v13, v14, v15);
      v7 = v16;
      a2 = v17;
      v8 = v16 >> 8;
      if ( (v16 & 0xF) == 0 )
        break;
      v10 = jv_object_iter_next(a3, a4, v10);
    }
    while ( (_DWORD)v10 != -2 );
  }
  jv_free(a3, a4);
  return v7 | (v8 << 8);
}
