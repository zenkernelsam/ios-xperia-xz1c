// _jv_group @ 0x1003c7f58
unsigned __int64 __fastcall jv_group(__int64 a1, _DWORD *a2, __int64 a3, _DWORD *a4)
{
  unsigned __int64 v8; // x0
  _QWORD *v9; // x1
  int v10; // w23
  unsigned __int64 v11; // x0
  _QWORD *v12; // x1
  unsigned __int64 v13; // x0
  _QWORD *v14; // x1
  int v15; // w26
  __int64 v16; // x19
  unsigned __int64 v17; // x21
  _QWORD *v18; // x1
  _QWORD *v19; // x20
  __int64 v20; // x22
  _DWORD *v21; // x23
  unsigned __int64 v22; // x0
  _QWORD *v23; // x1
  __int64 v24; // x24
  _QWORD *v25; // x1
  _QWORD *v26; // x25
  _QWORD **v27; // x28
  __int64 v28; // x19
  __int64 v29; // x26
  _QWORD *v30; // x1
  _QWORD *v31; // x27
  unsigned __int64 v32; // x0
  _QWORD *v33; // x1
  _QWORD *v34; // x1
  _QWORD *v35; // x1
  _QWORD *v36; // x1
  __int64 v38; // [xsp+8h] [xbp-58h]

  if ( (unsigned int)jv_get_kind(a1) != 6 )
    sub_100524464();
  if ( (unsigned int)jv_get_kind(a3) != 6 )
    sub_10052448C();
  v8 = jv_copy(a1, a2);
  v10 = jv_array_length(v8, v9);
  v11 = jv_copy(a3, a4);
  if ( v10 != (unsigned int)jv_array_length(v11, v12) )
    sub_1005244B4();
  v13 = jv_copy(a1, a2);
  v15 = jv_array_length(v13, v14);
  v16 = sub_1003C7DE0(a1, a2, a3, a4);
  v17 = jv_array();
  v19 = v18;
  if ( v15 >= 1 )
  {
    v20 = *(_QWORD *)(v16 + 16);
    v21 = *(_DWORD **)(v16 + 24);
    v22 = jv_array();
    v24 = jv_array_append(v22, v23, *(_QWORD *)v16, *(_QWORD **)(v16 + 8));
    v26 = v25;
    v38 = v16;
    if ( v15 != 1 )
    {
      v27 = (_QWORD **)(v16 + 64);
      v28 = (unsigned int)v15 - 1LL;
      do
      {
        v29 = jv_copy(v20, v21);
        v31 = v30;
        v32 = jv_copy((__int64)*(v27 - 1), *v27);
        if ( (unsigned int)jv_equal(v29, v31, v32, v33) )
        {
          jv_free((unsigned __int8)*(v27 - 1), *v27);
        }
        else
        {
          jv_free(v20, v21);
          v20 = (__int64)*(v27 - 1);
          v21 = *v27;
          v17 = jv_array_append(v17, v19, v24, v26);
          v19 = v34;
          v24 = jv_array();
          v26 = v35;
        }
        v24 = jv_array_append(v24, v26, (__int64)*(v27 - 3), *(v27 - 2));
        v26 = v36;
        v27 += 5;
        --v28;
      }
      while ( v28 );
    }
    jv_free(v20, v21);
    v17 = jv_array_append(v17, v19, v24, v26);
    v16 = v38;
  }
  jv_mem_free((void *)v16);
  return v17;
}
