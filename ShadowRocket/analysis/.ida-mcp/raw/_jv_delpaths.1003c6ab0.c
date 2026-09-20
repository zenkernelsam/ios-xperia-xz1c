// _jv_delpaths @ 0x1003c6ab0
__int64 __fastcall jv_delpaths(__int64 a1, _QWORD *a2, __int64 a3, _DWORD *a4)
{
  __int64 v8; // x0
  __int64 v9; // x1
  __int64 v10; // x22
  _DWORD *v11; // x1
  _DWORD *v12; // x21
  unsigned __int64 v13; // x0
  _QWORD *v14; // x1
  int v15; // w0
  int v16; // w25
  int v17; // w26
  unsigned __int8 v18; // w0
  _QWORD *v19; // x1
  char v20; // w24
  _QWORD *v21; // x1
  _QWORD *v22; // x23
  unsigned __int64 v23; // x0
  _QWORD *v24; // x1
  unsigned __int8 v25; // w0
  _QWORD *v26; // x1
  unsigned __int64 v27; // x0
  _QWORD *v28; // x1
  __int64 v30; // x0
  __int64 v31; // x1
  __int64 kind; // x0
  __int64 v33; // x1
  char *v34; // x0
  __int64 v35; // x0
  __int64 v36; // x1
  __int64 v37; // x19

  if ( (unsigned int)jv_get_kind(a3) == 6 )
  {
    v8 = jv_copy(a3, a4);
    v10 = jv_sort(a3, a4, v8, v9);
    v12 = v11;
    v13 = jv_copy(v10, v11);
    v15 = jv_array_length(v13, v14);
    if ( v15 < 1 )
    {
LABEL_6:
      v23 = jv_copy(v10, v12);
      if ( (unsigned int)jv_array_length(v23, v24) )
      {
        v25 = jv_copy(v10, v12);
        v27 = jv_array_get(v25, v26);
        if ( (unsigned int)jv_array_length(v27, v28) )
        {
          return sub_1003C6DF0(a1, a2, v10, v12, 0);
        }
        else
        {
          jv_free(v10, v12);
          jv_free(a1, a2);
          return jv_null();
        }
      }
      else
      {
        jv_free(v10, v12);
        return a1;
      }
    }
    else
    {
      v16 = v15;
      v17 = 0;
      while ( 1 )
      {
        v18 = jv_copy(v10, v12);
        v20 = jv_array_get(v18, v19);
        v22 = v21;
        if ( (unsigned int)jv_get_kind(v20) != 6 )
          break;
        jv_free(v20, v22);
        if ( v16 == ++v17 )
          goto LABEL_6;
      }
      jv_free(a1, a2);
      jv_free(v10, v12);
      kind = jv_get_kind(v20);
      v34 = jv_kind_name(kind, v33);
      v35 = jv_string_fmt("Path must be specified as array, not %s", v34);
      v37 = jv_invalid_with_msg(v35, v36);
      jv_free(v20, v22);
      return v37;
    }
  }
  else
  {
    jv_free(a1, a2);
    jv_free(a3, a4);
    v30 = jv_string("Paths must be specified as an array");
    return jv_invalid_with_msg(v30, v31);
  }
}
