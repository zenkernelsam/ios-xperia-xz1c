// _jv_keys_unsorted @ 0x1003c7694
__int64 __fastcall jv_keys_unsorted(unsigned __int64 a1, _DWORD *a2)
{
  __int64 v4; // x0
  _QWORD *v5; // x1
  unsigned int v6; // w0
  unsigned __int64 v7; // x21
  _QWORD *v8; // x1
  _QWORD *v9; // x22
  __int64 i; // x0
  __int64 v11; // x23
  __int64 v12; // x24
  _QWORD *v13; // x1
  _QWORD *v14; // x25
  unsigned __int8 v15; // w26
  _QWORD *v16; // x1
  _QWORD *v17; // x27
  _QWORD *v18; // x1

  if ( (unsigned int)jv_get_kind(a1) != 7 )
    return jv_keys(a1, a2);
  v4 = jv_copy(a1, a2);
  v6 = jv_object_length(v4, v5);
  v7 = jv_array_sized(v6);
  v9 = v8;
  for ( i = jv_object_iter(a1, (__int64)a2); ; i = jv_object_iter_next(a1, (__int64)a2, v11) )
  {
    v11 = i;
    if ( !jv_object_iter_valid(a1, (__int64)a2, i) )
      break;
    v12 = jv_object_iter_key(a1, (__int64)a2, v11);
    v14 = v13;
    v15 = jv_object_iter_value(a1, (__int64)a2, v11);
    v17 = v16;
    v7 = jv_array_append(v7, v9, v12, v14);
    v9 = v18;
    jv_free(v15, v17);
  }
  jv_free(a1, a2);
  return v7;
}
