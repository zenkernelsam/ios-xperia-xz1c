// _jv_object_merge_recursive @ 0x1003c4bd8
unsigned __int64 __fastcall jv_object_merge_recursive(unsigned __int64 a1, _QWORD *a2, unsigned __int64 a3, _QWORD *a4)
{
  unsigned __int8 v7; // w22
  unsigned __int64 v8; // x28
  __int64 v9; // x0
  __int64 v10; // x23
  __int64 v11; // x24
  _QWORD *v12; // x1
  _QWORD *v13; // x25
  __int64 v14; // x26
  __int64 v15; // x1
  __int64 v16; // x27
  __int64 v17; // x22
  __int64 v18; // x0
  _QWORD *v19; // x1
  __int64 v20; // x1
  unsigned __int64 v21; // x0
  _QWORD *v22; // x1

  if ( (a1 & 0xF) != 7 )
    sub_100523F64();
  if ( (a3 & 0xF) != 7 )
    sub_100523F8C();
  v7 = a1;
  v8 = a1 >> 8;
  v9 = jv_object_iter(a3, (__int64)a4);
  if ( (_DWORD)v9 != -2 )
  {
    v10 = v9;
    do
    {
      v11 = jv_object_iter_key(a3, (__int64)a4, v10);
      v13 = v12;
      v14 = jv_object_iter_value(a3, (__int64)a4, v10);
      v16 = v15;
      if ( (v7 & 0x80) != 0 )
        ++*(_DWORD *)a2;
      if ( (v11 & 0x80) != 0 )
        ++*(_DWORD *)v13;
      v17 = v7 | (v8 << 8);
      v18 = jv_object_get(v17, a2, v11, v13);
      if ( (v18 & 0xF) == 7 && (v14 & 0xF) == 7 )
      {
        v14 = jv_object_merge_recursive(v18, v19, v14, v16);
        v16 = v20;
      }
      else
      {
        jv_free(v18, v19);
      }
      v21 = jv_object_set(v17, (__int64)a2, v11, v13, v14, v16);
      v7 = v21;
      a2 = v22;
      v8 = v21 >> 8;
      if ( (v21 & 0xF) == 0 )
        break;
      v10 = jv_object_iter_next(a3, (__int64)a4, v10);
    }
    while ( (_DWORD)v10 != -2 );
  }
  jv_free(a3, a4);
  return v7 | (v8 << 8);
}
