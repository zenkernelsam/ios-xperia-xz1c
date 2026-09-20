// _onig_node_str_cat @ 0x1003e4814
__int64 __fastcall onig_node_str_cat(__int64 a1, void *__src, int a3)
{
  int v3; // w25
  char *v6; // x21
  __int64 v7; // x24
  int v8; // w9
  int v9; // w8
  bool v10; // cc
  int v11; // w26
  int v12; // w8
  _BYTE *v13; // x0
  __int64 v14; // x23
  size_t v15; // x22
  char *v16; // x21
  _BYTE *v18; // x0
  _BYTE *v19; // x23

  v3 = a3 - (_DWORD)__src;
  if ( a3 - (int)__src < 1 )
    return 0;
  v6 = *(char **)(a1 + 16);
  v7 = *(_QWORD *)(a1 + 24) - (_QWORD)v6;
  v8 = *(_DWORD *)(a1 + 60);
  v9 = v7 + v3;
  v10 = v8 <= 0 && v9 < 24;
  if ( v10 || (v11 = v9 + 16, v9 + 16 <= v8) )
  {
    v14 = (int)v7;
    v15 = v3 & 0x7FFFFFFF;
    v16 = &v6[(int)v7];
    memcpy(v16, __src, v15);
    v16[v15] = 0;
LABEL_11:
    *(_QWORD *)(a1 + 24) = *(_QWORD *)(a1 + 16) + v15 + v14;
    return 0;
  }
  v12 = v9 + 17;
  if ( v6 == (char *)(a1 + 36) )
  {
    v18 = malloc(v12);
    if ( v18 )
    {
      v19 = v18;
      if ( (int)v7 >= 1 )
      {
        memcpy(v18, v6, v7 & 0x7FFFFFFF);
        v19[v7 & 0x7FFFFFFF] = 0;
      }
      goto LABEL_18;
    }
  }
  else
  {
    if ( v6 )
      v13 = realloc(*(void **)(a1 + 16), v12);
    else
      v13 = malloc(v12);
    v19 = v13;
    if ( v13 )
    {
LABEL_18:
      v15 = v3 & 0x7FFFFFFF;
      memcpy(&v19[v7], __src, v15);
      v19[v7 + v15] = 0;
      *(_QWORD *)(a1 + 16) = v19;
      v14 = (int)v7;
      *(_DWORD *)(a1 + 60) = v11;
      goto LABEL_11;
    }
  }
  return 4294967291LL;
}
