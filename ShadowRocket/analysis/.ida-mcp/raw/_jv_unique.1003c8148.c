// _jv_unique @ 0x1003c8148
unsigned __int64 __fastcall jv_unique(__int64 a1, _DWORD *a2, __int64 a3, _DWORD *a4)
{
  unsigned __int64 v8; // x0
  _QWORD *v9; // x1
  int v10; // w23
  unsigned __int64 v11; // x0
  _QWORD *v12; // x1
  unsigned __int64 v13; // x0
  _QWORD *v14; // x1
  int v15; // w24
  char *v16; // x19
  unsigned __int64 v17; // x21
  _QWORD *v18; // x1
  _QWORD *v19; // x20
  __int64 v20; // x22
  _DWORD *v21; // x1
  _DWORD *v22; // x23
  __int64 v23; // x26
  char *v24; // x27
  __int64 v25; // x24
  _QWORD *v26; // x1
  _QWORD *v27; // x25
  unsigned __int64 v28; // x0
  _QWORD *v29; // x1
  _QWORD *v30; // x1

  if ( (unsigned int)jv_get_kind(a1) != 6 )
    sub_1005244DC();
  if ( (unsigned int)jv_get_kind(a3) != 6 )
    sub_100524504();
  v8 = jv_copy(a1, a2);
  v10 = jv_array_length(v8, v9);
  v11 = jv_copy(a3, a4);
  if ( v10 != (unsigned int)jv_array_length(v11, v12) )
    sub_10052452C();
  v13 = jv_copy(a1, a2);
  v15 = jv_array_length(v13, v14);
  v16 = (char *)sub_1003C7DE0(a1, a2, a3, a4);
  v17 = jv_array();
  v19 = v18;
  v20 = jv_invalid();
  v22 = v21;
  if ( v15 >= 1 )
  {
    v23 = (unsigned int)v15;
    v24 = v16 + 16;
    do
    {
      v25 = jv_copy(v20, v22);
      v27 = v26;
      v28 = jv_copy(*(_QWORD *)v24, *((_DWORD **)v24 + 1));
      if ( (unsigned int)jv_equal(v25, v27, v28, v29) )
      {
        jv_free(*(_QWORD *)v24, *((_QWORD **)v24 + 1));
        jv_free(*((_QWORD *)v24 - 2), *((_QWORD **)v24 - 1));
      }
      else
      {
        jv_free(v20, v22);
        v20 = *(_QWORD *)v24;
        v22 = (_DWORD *)*((_QWORD *)v24 + 1);
        v17 = jv_array_append(v17, v19, *((_QWORD *)v24 - 2), *((_QWORD **)v24 - 1));
        v19 = v30;
      }
      v24 += 40;
      --v23;
    }
    while ( v23 );
  }
  jv_free(v20, v22);
  jv_mem_free(v16);
  return v17;
}
