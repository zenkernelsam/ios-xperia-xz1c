// _jv_cmp @ 0x1003c7a6c
__int64 __fastcall jv_cmp(__int64 a1, _DWORD *a2, __int64 a3, _DWORD *a4)
{
  int kind; // w24
  int v9; // w25
  int v10; // w0
  __int64 v11; // x0
  __int64 v12; // x27
  int v13; // w23
  unsigned __int64 v14; // x0
  _QWORD *v15; // x1
  int v16; // w24
  unsigned __int64 v17; // x0
  _QWORD *v18; // x1
  int v19; // w0
  unsigned __int8 v20; // w0
  _QWORD *v21; // x1
  __int64 v22; // x24
  unsigned __int8 v23; // w0
  _QWORD *v24; // x1
  __int64 v25; // x23
  unsigned __int64 v26; // x0
  _QWORD *v27; // x1
  __int64 v28; // x23
  _DWORD *v29; // x1
  _DWORD *v30; // x24
  unsigned __int64 v31; // x0
  _QWORD *v32; // x1
  __int64 v33; // x0
  __int64 v34; // x0
  unsigned __int64 v35; // x0
  _QWORD *v36; // x1
  int v37; // w26
  _DWORD *v38; // x25
  unsigned __int8 v39; // w0
  _QWORD *v40; // x1
  __int64 v41; // x27
  _DWORD *v42; // x1
  _DWORD *v43; // x28
  __int64 v44; // x23
  _QWORD *v45; // x1
  _QWORD *v46; // x24
  unsigned __int8 v47; // w0
  _QWORD *v48; // x1
  __int64 v49; // x23
  __int64 v50; // x0
  _QWORD *v51; // x1
  __int64 v52; // x0
  __int64 v54; // [xsp+0h] [xbp-80h]
  int v55; // [xsp+Ch] [xbp-74h]
  _QWORD v56[2]; // [xsp+10h] [xbp-70h] BYREF
  _QWORD v57[2]; // [xsp+20h] [xbp-60h] BYREF

  v57[0] = a1;
  v57[1] = a2;
  v56[0] = a3;
  v56[1] = a4;
  kind = jv_get_kind(a1);
  v9 = jv_get_kind(a3);
  v10 = jv_get_kind(a1);
  if ( kind != v9 )
  {
    v12 = v10 - (unsigned int)jv_get_kind(a3);
    goto LABEL_33;
  }
  if ( v10 <= 3 )
  {
    if ( (unsigned int)(v10 - 1) < 3 )
    {
      v12 = 0;
      goto LABEL_33;
    }
    goto LABEL_34;
  }
  if ( v10 <= 5 )
  {
    if ( v10 == 4 )
    {
      if ( jvp_number_is_nan(a1, (__int64)a2) )
      {
        v25 = jv_null();
        jv_copy(a3, a4);
      }
      else
      {
        if ( !jvp_number_is_nan(a3, (__int64)a4) )
        {
          v11 = jvp_number_cmp(a1, (__int64)a2, a3, (__int64)a4);
          goto LABEL_24;
        }
        v25 = jv_copy(a1, a2);
        jv_null();
      }
      v11 = jv_cmp(v25);
    }
    else
    {
      v11 = sub_1003C79F0(v57, v56);
    }
LABEL_24:
    v12 = v11;
    goto LABEL_33;
  }
  if ( v10 != 7 )
  {
    if ( v10 == 6 )
    {
      v13 = 0;
      while ( 1 )
      {
        v14 = jv_copy(a1, a2);
        v16 = jv_array_length(v14, v15);
        v17 = jv_copy(a3, a4);
        v19 = jv_array_length(v17, v18);
        if ( v13 >= v16 || v13 >= v19 )
          break;
        v20 = jv_copy(a1, a2);
        v22 = jv_array_get(v20, v21);
        v23 = jv_copy(a3, a4);
        jv_array_get(v23, v24);
        v11 = jv_cmp(v22);
        ++v13;
        if ( (_DWORD)v11 )
          goto LABEL_24;
      }
      v12 = (v13 >= v19) - (unsigned int)(v13 >= v16);
      goto LABEL_33;
    }
LABEL_34:
    sub_1005243C4();
  }
  v26 = jv_copy(a1, a2);
  v28 = jv_keys(v26, v27);
  v30 = v29;
  v31 = jv_copy(a3, a4);
  jv_keys(v31, v32);
  v33 = jv_copy(v28, v30);
  v34 = jv_cmp(v33);
  if ( (_DWORD)v34 )
  {
    v12 = v34;
  }
  else
  {
    v35 = jv_copy(v28, v30);
    v55 = jv_array_length(v35, v36);
    if ( v55 < 1 )
    {
LABEL_29:
      v12 = 0;
    }
    else
    {
      v37 = 0;
      v54 = v28;
      while ( 1 )
      {
        v38 = v30;
        v39 = jv_copy(v28, v30);
        v41 = jv_array_get(v39, v40);
        v43 = v42;
        v44 = jv_copy(a1, a2);
        v46 = v45;
        v47 = jv_copy(v41, v43);
        v49 = jv_object_get(v44, v46, v47, v48);
        v50 = jv_copy(a3, a4);
        jv_object_get(v50, v51, v41, v43);
        v52 = jv_cmp(v49);
        if ( (_DWORD)v52 )
          break;
        ++v37;
        v28 = v54;
        v30 = v38;
        if ( v55 == v37 )
          goto LABEL_29;
      }
      v12 = v52;
      LOBYTE(v28) = v54;
      v30 = v38;
    }
  }
  jv_free(v28, v30);
LABEL_33:
  jv_free(a1, a2);
  jv_free(a3, a4);
  return v12;
}
