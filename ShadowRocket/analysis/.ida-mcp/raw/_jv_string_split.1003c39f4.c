// _jv_string_split @ 0x1003c39f4
unsigned __int64 __fastcall jv_string_split(unsigned __int8 a1, _QWORD *a2, unsigned __int8 a3, _QWORD *a4)
{
  char *v8; // x26
  unsigned int v9; // w25
  unsigned __int64 v10; // x24
  unsigned int v11; // w27
  __int64 v12; // x23
  unsigned __int64 v13; // x25
  char *v14; // x0
  char *v15; // x20
  __int64 v16; // x0
  _QWORD *v17; // x1
  __int64 v18; // x1
  __int64 v19; // x0
  _QWORD *v20; // x1
  __int64 v21; // x1
  __int64 v22; // x0
  __int64 v23; // x26
  int v24; // w28
  int v25; // w1
  int v26; // w20
  size_t v27; // x0
  __int64 v28; // x0
  _QWORD *v29; // x1
  __int64 v30; // x1
  unsigned __int8 v32; // [xsp+8h] [xbp-68h]
  unsigned int v33; // [xsp+14h] [xbp-5Ch] BYREF
  _BYTE __src[5]; // [xsp+1Bh] [xbp-55h] BYREF

  if ( (a1 & 0xF) != 5 )
    sub_100523B04();
  if ( (a3 & 0xF) != 5 )
    sub_100523B2C();
  if ( (a1 & 0x80) != 0 )
    ++*(_DWORD *)a2;
  v8 = (char *)(a2 + 2);
  v9 = jv_string_length_bytes(a1, (__int64)a2);
  if ( (a3 & 0x80) != 0 )
    ++*(_DWORD *)a4;
  v10 = (unsigned __int64)a2 + v9 + 16;
  v11 = jv_string_length_bytes(a3, (__int64)a4);
  v12 = jv_mem_alloc(272);
  *(_QWORD *)v12 = 1;
  *(_DWORD *)(v12 + 8) = 16;
  v32 = a3;
  if ( !v11 )
  {
    v22 = jvp_utf8_next(a2 + 2, v10, &v33);
    if ( v22 )
    {
      v23 = v22;
      v13 = 134;
      do
      {
        v24 = jv_string_sized("", 0);
        v26 = v25;
        v27 = jvp_utf8_encode(v33, __src);
        v28 = sub_1003C38CC(v24, v26, __src, v27);
        v13 = jv_array_append(v13, (_QWORD *)v12, v28, v29);
        v12 = v30;
        if ( (v13 & 0xF) == 0 )
          break;
        v23 = jvp_utf8_next(v23, v10, &v33);
      }
      while ( v23 );
      goto LABEL_24;
    }
LABEL_23:
    v13 = 134;
    goto LABEL_24;
  }
  if ( !v9 )
    goto LABEL_23;
  v13 = 134;
  do
  {
    v14 = (char *)_jq_memmem(v8, v10 - (_QWORD)v8, a4 + 2, v11);
    if ( v14 )
      v15 = v14;
    else
      v15 = (char *)v10;
    v16 = jv_string_sized(v8, (unsigned int)((_DWORD)v15 - (_DWORD)v8));
    v13 = jv_array_append(v13, (_QWORD *)v12, v16, v17);
    v12 = v18;
    if ( (v13 & 0xF) == 0 )
      break;
    v8 = &v15[v11];
    if ( v8 == (char *)v10 )
    {
      v19 = jv_string_sized("", 0);
      v13 = jv_array_append(v13, (_QWORD *)v12, v19, v20);
      v12 = v21;
    }
  }
  while ( (unsigned __int64)v8 < v10 );
LABEL_24:
  jv_free(a1, a2);
  jv_free(v32, a4);
  return v13;
}
