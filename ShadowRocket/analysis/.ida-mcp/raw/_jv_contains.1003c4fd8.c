// _jv_contains @ 0x1003c4fd8
__int64 __fastcall jv_contains(unsigned __int64 a1, _QWORD *a2, unsigned __int64 a3, _QWORD *a4)
{
  int v8; // w8
  __int64 v9; // x0
  __int64 v10; // x23
  unsigned __int8 v11; // w26
  _QWORD *v12; // x1
  _QWORD *v13; // x27
  __int64 v14; // x0
  __int64 v15; // x25
  int v16; // w0
  int v17; // w23
  int v18; // w24
  unsigned __int8 v19; // w26
  _QWORD *v20; // x1
  _QWORD *v21; // x25
  int v22; // w0
  int v23; // w27
  int v24; // w28
  __int64 v25; // x0
  __int64 v26; // x0
  __int64 v27; // x1
  unsigned int v28; // w23
  __int64 v29; // x0
  __int64 v30; // x1

  v8 = a1 & 0xF;
  if ( v8 != (a3 & 0xF) )
    goto LABEL_48;
  switch ( v8 )
  {
    case 5:
      if ( (a3 & 0x80) != 0 )
        ++*(_DWORD *)a4;
      v26 = jv_string_length_bytes(a3, (__int64)a4);
      if ( !(_DWORD)v26 )
        goto LABEL_41;
      if ( (a1 & 0xF) != 5 )
        sub_100523A1C(v26, v27);
      v28 = v26;
      if ( (a1 & 0x80) != 0 )
        ++*(_DWORD *)a2;
      v29 = jv_string_length_bytes(a1, (__int64)a2);
      if ( (a3 & 0xF) != 5 )
        sub_100523A1C(v29, v30);
      v15 = _jq_memmem(a2 + 2, (unsigned int)v29, a4 + 2, v28) != 0;
      goto LABEL_49;
    case 6:
      if ( (a3 & 0x80) != 0 )
        ++*(_DWORD *)a4;
      v16 = jv_array_length(a3, a4);
      if ( v16 < 1 )
        goto LABEL_41;
      v17 = v16;
      v18 = 0;
      while ( 1 )
      {
        if ( (a3 & 0x80) != 0 )
          ++*(_DWORD *)a4;
        v19 = jv_array_get(a3, a4);
        v21 = v20;
        if ( (a1 & 0x80) != 0 )
          ++*(_DWORD *)a2;
        v22 = jv_array_length(a1, a2);
        if ( v22 < 1 )
          break;
        v23 = v22;
        v24 = 0;
        while ( 1 )
        {
          if ( (a1 & 0x80) != 0 )
            ++*(_DWORD *)a2;
          v25 = jv_array_get(a1, a2);
          if ( (v19 & 0x80) != 0 )
            ++*(_DWORD *)v21;
          if ( (unsigned int)jv_contains(v25) )
            break;
          if ( v23 == ++v24 )
            goto LABEL_47;
        }
        jv_free(v19, v21);
        ++v18;
        v15 = 1;
        if ( v18 == v17 )
          goto LABEL_49;
      }
LABEL_47:
      jv_free(v19, v21);
LABEL_48:
      v15 = 0;
      goto LABEL_49;
    case 7:
      if ( (a1 & 0xF) != 7 )
        sub_10052407C();
      if ( (a3 & 0xF) != 7 )
        sub_1005240A4();
      v9 = jv_object_iter(a3, (__int64)a4);
      if ( (_DWORD)v9 != -2 )
      {
        v10 = v9;
        do
        {
          v11 = jv_object_iter_key(a3, (__int64)a4, v10);
          v13 = v12;
          jv_object_iter_value(a3, (__int64)a4, v10);
          if ( (a1 & 0x80) != 0 )
            ++*(_DWORD *)a2;
          v14 = jv_object_get(a1, a2, v11, v13);
          v15 = jv_contains(v14);
          if ( !(_DWORD)v15 )
            break;
          v10 = jv_object_iter_next(a3, (__int64)a4, v10);
        }
        while ( (_DWORD)v10 != -2 );
        goto LABEL_49;
      }
LABEL_41:
      v15 = 1;
      goto LABEL_49;
  }
  if ( (a1 & 0x80) != 0 )
    ++*(_DWORD *)a2;
  if ( (a3 & 0x80) != 0 )
    ++*(_DWORD *)a4;
  v15 = jv_equal(a1, a2, a3, a4);
LABEL_49:
  jv_free(a1, a2);
  jv_free(a3, a4);
  return v15;
}
