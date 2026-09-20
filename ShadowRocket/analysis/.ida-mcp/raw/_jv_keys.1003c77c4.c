// _jv_keys @ 0x1003c77c4
__int64 __fastcall jv_keys(unsigned __int64 a1, _QWORD *a2)
{
  __int64 v4; // x0
  _QWORD *v5; // x1
  int v6; // w0
  __int64 v7; // x24
  size_t v8; // x22
  _QWORD *v9; // x21
  __int64 v10; // x23
  _QWORD *v11; // x27
  __int64 v12; // x25
  __int64 v13; // x1
  __int64 v14; // x26
  unsigned __int8 v15; // w0
  _QWORD *v16; // x1
  __int64 v17; // x22
  _QWORD *v18; // x1
  _QWORD *v19; // x23
  _QWORD **v20; // x25
  _QWORD *v21; // x1
  int v22; // w19
  __int64 v23; // x1
  __int64 v24; // x23
  unsigned int v25; // w20
  double v26; // d8
  __int64 v27; // x0
  _QWORD *v28; // x1
  __int64 v29; // x1

  if ( (unsigned int)jv_get_kind(a1) != 7 )
  {
    if ( (unsigned int)jv_get_kind(a1) != 6 )
      sub_10052439C();
    v22 = jv_array_length(a1, a2);
    v17 = jv_array();
    v24 = v23;
    if ( v22 >= 1 )
    {
      v25 = 0;
      v26 = 0.0;
      do
      {
        v27 = jv_number();
        v17 = jv_array_set(v17, v24, v25, v27, v28);
        v24 = v29;
        v26 = v26 + 1.0;
        ++v25;
      }
      while ( v22 != v25 );
    }
    return v17;
  }
  v4 = jv_copy(a1, a2);
  v6 = jv_object_length(v4, v5);
  if ( v6 )
  {
    LODWORD(v7) = v6;
    v8 = v6;
    v9 = jv_mem_calloc(v6, 0x10u);
    v10 = jv_object_iter(a1, (__int64)a2);
    if ( jv_object_iter_valid(a1, (__int64)a2, v10) )
    {
      v11 = v9 + 1;
      do
      {
        v12 = jv_object_iter_key(a1, (__int64)a2, v10);
        v14 = v13;
        v15 = jv_object_iter_value(a1, (__int64)a2, v10);
        *(v11 - 1) = v12;
        *v11 = v14;
        jv_free(v15, v16);
        v10 = jv_object_iter_next(a1, (__int64)a2, v10);
        v11 += 2;
      }
      while ( jv_object_iter_valid(a1, (__int64)a2, v10) );
    }
    qsort(v9, v8, 0x10u, (int (__cdecl *)(const void *, const void *))sub_1003C79F0);
    v17 = jv_array_sized(v7);
    v19 = v18;
    if ( (int)v7 >= 1 )
    {
      v7 = (unsigned int)v7;
      v20 = (_QWORD **)(v9 + 1);
      do
      {
        v17 = jv_array_append(v17, v19, (__int64)*(v20 - 1), *v20);
        v19 = v21;
        v20 += 2;
        --v7;
      }
      while ( v7 );
    }
    jv_mem_free(v9);
    jv_free(a1, a2);
    return v17;
  }
  jv_free(a1, a2);
  return jv_array();
}
