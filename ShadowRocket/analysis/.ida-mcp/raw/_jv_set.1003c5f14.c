// _jv_set @ 0x1003c5f14
__int64 __fastcall jv_set(__int64 a1, _QWORD *a2, __int64 a3, _QWORD *a4, __int64 a5, _QWORD *a6)
{
  int kind; // w25
  __int64 v13; // x0
  __int64 v14; // x1
  __int64 v15; // x0
  __int64 v16; // x1
  char *v17; // x25
  __int64 v18; // x0
  __int64 v19; // x1
  char *v20; // x0
  __int64 v21; // x0
  __int64 v22; // x1
  __int64 v23; // x25
  _QWORD *v24; // x1
  _QWORD *v26; // x1
  __int64 v27; // x0
  __int64 v28; // x23
  unsigned __int64 v29; // x0
  _QWORD *v30; // x1
  unsigned __int64 v31; // x0
  int v32; // w24
  int v33; // w26
  int v34; // w25
  unsigned __int64 v35; // x0
  _QWORD *v36; // x1
  int v37; // w23
  bool v38; // vf
  int v39; // w26
  int v40; // w25
  unsigned __int8 v41; // w0
  _QWORD *v42; // x1
  __int64 v43; // x0
  _QWORD *v44; // x1
  __int64 v45; // x0
  _QWORD *v46; // x1
  double v47; // d0
  double v48; // d8
  _QWORD *v49; // x1
  unsigned __int8 v50; // w0
  _QWORD *v51; // x1
  unsigned int v53; // w26
  unsigned __int8 v54; // w0
  _QWORD *v55; // x1
  __int64 v56; // x0
  _QWORD *v57; // x1
  __int64 v58; // x0
  _QWORD *v59; // x1
  _QWORD *v60; // x1
  int i; // w24
  unsigned __int8 v62; // w0
  _QWORD *v63; // x1
  __int64 v64; // x0
  _QWORD *v65; // x1
  _QWORD *v66; // x1
  int v67; // [xsp+14h] [xbp-6Ch]
  int v68; // [xsp+18h] [xbp-68h]
  int v69; // [xsp+1Ch] [xbp-64h]

  if ( !(unsigned int)jv_get_kind(a5) )
  {
    jv_free(a1, a2);
    jv_free(a3, a4);
    return a5;
  }
  kind = jv_get_kind(a1);
  if ( (unsigned int)jv_get_kind(a3) == 5 && ((unsigned int)jv_get_kind(a1) == 7 || kind == 1) )
  {
    if ( kind == 1 )
    {
      LOBYTE(a1) = jv_object();
      a2 = v24;
    }
    return jv_object_set(a1, (__int64)a2, a3, a4, a5, (__int64)a6);
  }
  if ( (unsigned int)jv_get_kind(a3) == 4 && ((unsigned int)jv_get_kind(a1) == 6 || kind == 1) )
  {
    if ( jvp_number_is_nan(a3, (__int64)a4) )
    {
      jv_free(a1, a2);
      jv_free(a3, a4);
      v13 = jv_string("Cannot set array element at NaN index");
      return jv_invalid_with_msg(v13, v14);
    }
    v47 = jv_number_value(a3, (__int64)a4);
    if ( v47 < -2147483650.0 )
      v47 = -2147483650.0;
    if ( v47 <= 2147483650.0 )
      v48 = v47;
    else
      v48 = 2147483650.0;
    if ( kind == 1 )
    {
      a1 = jv_array();
      a2 = v49;
    }
    a1 = jv_array_set(a1, (__int64)a2, (int)v48, a5, a6);
    v50 = a3;
    v51 = a4;
    goto LABEL_63;
  }
  if ( (unsigned int)jv_get_kind(a3) == 7 && ((unsigned int)jv_get_kind(a1) == 6 || kind == 1) )
  {
    if ( kind == 1 )
    {
      a1 = jv_array();
      a2 = v26;
    }
    v27 = jv_copy(a1, a2);
    v28 = sub_1003C5C38(v27);
    if ( (unsigned int)jv_get_kind(v28) != 3 )
    {
      jv_free(a1, a2);
      jv_free(a5, a6);
      return v28;
    }
    if ( (unsigned int)jv_get_kind(a5) != 6 )
    {
      jv_free(a1, a2);
      jv_free(a5, a6);
      v13 = jv_string_fmt("A slice of an array can only be assigned another array");
      return jv_invalid_with_msg(v13, v14);
    }
    v29 = jv_copy(a1, a2);
    v31 = jv_array_length(v29, v30);
    if ( v69 < 0 || (v32 = v68, v33 = v68 - v69, v68 < v69) || (v34 = v31, v68 > (int)v31) )
      sub_100524234(v31);
    v35 = jv_copy(a5, a6);
    v37 = jv_array_length(v35, v36);
    v38 = __OFSUB__(v33, v37);
    v39 = v33 - v37;
    if ( v39 < 0 != v38 )
    {
      if ( v34 > v68 && (unsigned int)jv_get_kind(a1) )
      {
        v40 = v34 - 1;
        do
        {
          v41 = jv_copy(a1, a2);
          v43 = jv_array_get(v41, v42);
          v45 = jv_array_set(a1, (__int64)a2, v37 + v69 - v68 + v40, v43, v44);
          a1 = v45;
          a2 = v46;
          if ( v40 <= v68 )
            break;
          --v40;
        }
        while ( (unsigned int)jv_get_kind(v45) );
      }
    }
    else if ( !((v39 < 0) ^ v38 | (v39 == 0)) )
    {
      if ( v68 < v34 && (unsigned int)jv_get_kind(a1) )
      {
        v67 = v39;
        v53 = v37 + v69;
        do
        {
          v54 = jv_copy(a1, a2);
          v56 = jv_array_get(v54, v55);
          v58 = jv_array_set(a1, (__int64)a2, v53, v56, v57);
          a1 = v58;
          a2 = v59;
          if ( v34 - 1 == v32 )
            break;
          ++v53;
          ++v32;
        }
        while ( (unsigned int)jv_get_kind(v58) );
        v39 = v67;
      }
      if ( (unsigned int)jv_get_kind(a1) )
      {
        a1 = jv_array_slice(a1, a2, 0, v34 - v39);
        a2 = v60;
      }
    }
    if ( v37 >= 1 )
    {
      for ( i = 0; i != v37; ++i )
      {
        if ( !(unsigned int)jv_get_kind(a1) )
          break;
        v62 = jv_copy(a5, a6);
        v64 = jv_array_get(v62, v63);
        a1 = jv_array_set(a1, (__int64)a2, v69 + i, v64, v65);
        a2 = v66;
      }
    }
    v50 = a5;
    v51 = a6;
LABEL_63:
    jv_free(v50, v51);
    return a1;
  }
  if ( (unsigned int)jv_get_kind(a3) == 7 && (unsigned int)jv_get_kind(a1) == 5 )
  {
    jv_free(a1, a2);
    jv_free(a3, a4);
    jv_free(a5, a6);
    v13 = jv_string_fmt("Cannot update string slices");
    return jv_invalid_with_msg(v13, v14);
  }
  v15 = jv_get_kind(a3);
  v17 = jv_kind_name(v15, v16);
  v18 = jv_get_kind(a1);
  v20 = jv_kind_name(v18, v19);
  v21 = jv_string_fmt("Cannot update field at %s index of %s", v17, v20);
  v23 = jv_invalid_with_msg(v21, v22);
  jv_free(a1, a2);
  jv_free(a3, a4);
  jv_free(a5, a6);
  return v23;
}
