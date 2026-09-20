// _jv_setpath @ 0x1003c66a0
__int64 __fastcall jv_setpath(__int64 a1, _QWORD *a2, __int64 a3, _QWORD *a4, __int64 a5, _QWORD *a6)
{
  unsigned __int64 v12; // x0
  _QWORD *v13; // x1
  unsigned __int8 v14; // w0
  _QWORD *v15; // x1
  __int64 v16; // x23
  _DWORD *v17; // x1
  _DWORD *v18; // x24
  unsigned __int64 v19; // x0
  _QWORD *v20; // x1
  int v21; // w0
  _QWORD *v22; // x1
  _QWORD *v23; // x26
  int kind; // w25
  __int64 v25; // x27
  _QWORD *v26; // x1
  _QWORD *v27; // x28
  unsigned __int64 v28; // x0
  _QWORD *v29; // x1
  unsigned __int64 v30; // x0
  unsigned __int64 v31; // x28
  _QWORD *v32; // x1
  _QWORD *v33; // x27
  __int64 v34; // x0
  __int64 v35; // x1
  unsigned __int8 v37; // w0
  _QWORD *v38; // x1
  __int64 v39; // x25
  _QWORD *v40; // x1
  _QWORD *v41; // x26
  __int64 v42; // x0
  _QWORD *v43; // x1
  _QWORD *v44; // x1
  __int64 v45; // x4
  _QWORD *v46; // x1
  _QWORD *v47; // [xsp+0h] [xbp-60h]
  unsigned __int8 v48; // [xsp+8h] [xbp-58h]

  if ( (unsigned int)jv_get_kind(a3) != 6 )
  {
    jv_free(a5, a6);
    jv_free(a1, a2);
    jv_free(a3, a4);
    v34 = jv_string("Path must be specified as an array");
    return jv_invalid_with_msg(v34, v35);
  }
  if ( (unsigned int)jv_get_kind(a1) )
  {
    v12 = jv_copy(a3, a4);
    if ( !(unsigned int)jv_array_length(v12, v13) )
    {
      jv_free(a3, a4);
      jv_free(a1, a2);
      return a5;
    }
    v14 = jv_copy(a3, a4);
    v16 = jv_array_get(v14, v15);
    v18 = v17;
    v19 = jv_copy(a3, a4);
    v21 = jv_array_length(v19, v20);
    v48 = jv_array_slice(a3, a4, 1, v21);
    v23 = v22;
    kind = jv_get_kind(v16);
    v25 = jv_copy(a1, a2);
    v27 = v26;
    v28 = jv_copy(v16, v18);
    v30 = jv_get(v25, v27, v28, v29);
    v31 = v30;
    v33 = v32;
    if ( kind == 7 )
      goto LABEL_12;
    if ( !(unsigned int)jv_get_kind(v30) )
    {
      jv_free(a1, a2);
      jv_free(v16, v18);
      jv_free(v48, v23);
      jv_free(a5, a6);
      return v31;
    }
    v47 = v23;
    v39 = jv_copy(v16, v18);
    v41 = v40;
    v42 = jv_null();
    a1 = jv_set(a1, a2, v39, v41, v42, v43);
    a2 = v44;
    if ( (unsigned int)jv_get_kind(a1) )
    {
LABEL_12:
      v45 = jv_setpath();
      return jv_set(a1, a2, v16, v18, v45, v46);
    }
    jv_free(v31, v33);
    jv_free(v16, v18);
    jv_free(v48, v47);
    v37 = a5;
    v38 = a6;
  }
  else
  {
    jv_free(a5, a6);
    v37 = a3;
    v38 = a4;
  }
  jv_free(v37, v38);
  return a1;
}
