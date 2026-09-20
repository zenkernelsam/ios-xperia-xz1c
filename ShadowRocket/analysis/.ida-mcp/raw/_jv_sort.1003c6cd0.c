// _jv_sort @ 0x1003c6cd0
__int64 __fastcall jv_sort(__int64 a1, _DWORD *a2, __int64 a3, _DWORD *a4)
{
  unsigned __int64 v8; // x0
  _QWORD *v9; // x1
  int v10; // w23
  unsigned __int64 v11; // x0
  _QWORD *v12; // x1
  unsigned __int64 v13; // x0
  _QWORD *v14; // x1
  int v15; // w23
  char *v16; // x19
  __int64 v17; // x20
  __int64 v18; // x1
  __int64 v19; // x21
  __int64 v20; // x22
  char *v21; // x24
  __int64 v22; // x1

  if ( (unsigned int)jv_get_kind(a1) != 6 )
    sub_1005242AC();
  if ( (unsigned int)jv_get_kind(a3) != 6 )
    sub_1005242D4();
  v8 = jv_copy(a1, a2);
  v10 = jv_array_length(v8, v9);
  v11 = jv_copy(a3, a4);
  if ( v10 != (unsigned int)jv_array_length(v11, v12) )
    sub_1005242FC();
  v13 = jv_copy(a1, a2);
  v15 = jv_array_length(v13, v14);
  v16 = (char *)sub_1003C7DE0(a1, a2, a3, a4);
  v17 = jv_array();
  v19 = v18;
  if ( v15 >= 1 )
  {
    v20 = 0;
    v21 = v16 + 16;
    do
    {
      jv_free(*(_QWORD *)v21, *((_QWORD **)v21 + 1));
      v17 = jv_array_set(v17, v19, v20, *((_QWORD *)v21 - 2), *((_QWORD **)v21 - 1));
      v19 = v22;
      ++v20;
      v21 += 40;
    }
    while ( v15 != v20 );
  }
  jv_mem_free(v16);
  return v17;
}
