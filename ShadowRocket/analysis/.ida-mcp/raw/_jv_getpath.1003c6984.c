// _jv_getpath @ 0x1003c6984
__int64 __fastcall jv_getpath(unsigned __int64 a1, _QWORD *a2, __int64 a3, _QWORD *a4)
{
  __int64 v5; // x22
  char i; // w0
  unsigned __int64 v9; // x0
  _QWORD *v10; // x1
  unsigned __int8 v11; // w0
  _QWORD *v12; // x1
  unsigned __int64 v13; // x23
  _QWORD *v14; // x1
  _QWORD *v15; // x24
  unsigned __int64 v16; // x0
  _QWORD *v17; // x1
  int v18; // w0
  _QWORD *v19; // x1
  _QWORD *v20; // x1
  __int64 v21; // x0
  __int64 v22; // x1

  v5 = a3;
  for ( i = a3; ; i = v5 )
  {
    if ( (unsigned int)jv_get_kind(i) != 6 )
    {
      jv_free(a1, a2);
      jv_free(v5, a4);
      v21 = jv_string("Path must be specified as an array");
      return jv_invalid_with_msg(v21, v22);
    }
    if ( !(unsigned int)jv_get_kind(a1) )
      break;
    v9 = jv_copy(v5, a4);
    if ( !(unsigned int)jv_array_length(v9, v10) )
      break;
    v11 = jv_copy(v5, a4);
    v13 = jv_array_get(v11, v12);
    v15 = v14;
    v16 = jv_copy(v5, a4);
    v18 = jv_array_length(v16, v17);
    v5 = jv_array_slice(v5, a4, 1, v18);
    a4 = v19;
    a1 = jv_get(a1, a2, v13, v15);
    a2 = v20;
  }
  jv_free(v5, a4);
  return a1;
}
