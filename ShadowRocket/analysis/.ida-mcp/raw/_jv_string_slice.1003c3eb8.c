// _jv_string_slice @ 0x1003c3eb8
__int64 __fastcall jv_string_slice(unsigned __int8 a1, _QWORD *a2, int a3, int a4)
{
  signed int v8; // w0
  int v9; // w8
  int v10; // w9
  unsigned int v11; // w10
  signed int v12; // w24
  bool v13; // cc
  signed int v14; // w8
  signed int v15; // w25
  unsigned int v16; // w22
  bool v17; // cc
  _QWORD *v18; // x26
  signed int v19; // w27
  char *v20; // x21
  __int64 v21; // x0
  __int64 v22; // x0
  int v23; // w23
  char *v24; // x22
  __int64 v25; // x19
  __int64 v26; // x1
  __int64 v27; // x20
  __int64 v28; // x21
  __int64 v29; // x22
  __int64 v30; // x21
  int v32; // [xsp+Ch] [xbp-54h] BYREF

  if ( (a1 & 0xF) != 5 )
    sub_100523B7C();
  if ( (a1 & 0x80) != 0 )
    ++*(_DWORD *)a2;
  v8 = jv_string_length_bytes(a1, (__int64)a2);
  v9 = (v8 & (a3 >> 31)) + a3;
  v10 = (v8 & (a4 >> 31)) + a4;
  v11 = v9 & ~(v9 >> 31);
  if ( v11 >= v8 )
    v11 = v8;
  if ( v9 <= (unsigned int)v8 )
    v12 = (v8 & (a3 >> 31)) + a3;
  else
    v12 = v11;
  v13 = v10 <= v8;
  if ( v10 >= v8 )
    v10 = v8;
  if ( v13 )
    v14 = v11;
  else
    v14 = v12;
  if ( v10 <= v14 )
    v15 = v14;
  else
    v15 = v10;
  if ( v12 < 0 || ((v16 = v8, v14 <= v8) ? (v17 = v15 < v12) : (v17 = 1), v17) )
    sub_100523BA4();
  v18 = a2 + 2;
  if ( v12 )
  {
    v19 = v12;
    v20 = (char *)(a2 + 2);
    while ( 1 )
    {
      v21 = jvp_utf8_next(v20, (char *)v18 + v16, &v32);
      if ( !v21 )
        break;
      if ( v32 == -1 )
      {
LABEL_35:
        jv_free(a1, a2);
        v25 = jv_string_sized("Invalid UTF-8 string", 20);
        v27 = v26;
        v28 = jv_mem_alloc(24);
        *(_DWORD *)v28 = 1;
        *(_QWORD *)(v28 + 8) = v25;
        *(_QWORD *)(v28 + 16) = v27;
        return 128;
      }
      v20 = (char *)v21;
      if ( !--v19 )
        goto LABEL_29;
    }
    jv_free(a1, a2);
    v30 = jv_mem_alloc(33);
    *(_DWORD *)v30 = 1;
    *(_QWORD *)(v30 + 8) = 0x1000000000LL;
    *(_QWORD *)(v30 + 16) = 0;
    *(_QWORD *)(v30 + 24) = 0;
    *(_BYTE *)(v30 + 32) = 0;
    return 133;
  }
  else
  {
    v20 = (char *)(a2 + 2);
LABEL_29:
    LODWORD(v22) = (_DWORD)v20;
    v23 = v15 - v12;
    if ( v15 > v12 )
    {
      v24 = (char *)v18 + v16;
      v22 = (__int64)v20;
      while ( 1 )
      {
        v22 = jvp_utf8_next(v22, v24, &v32);
        if ( !v22 )
          break;
        if ( v32 == -1 )
          goto LABEL_35;
        if ( !--v23 )
          goto LABEL_38;
      }
      LODWORD(v22) = (_DWORD)v24;
    }
LABEL_38:
    v29 = jv_string_sized(v20, (unsigned int)(v22 - (_DWORD)v20));
    jv_free(a1, a2);
  }
  return v29;
}
