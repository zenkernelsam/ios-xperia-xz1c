// _onig_free_body @ 0x1003d4c18
void **__fastcall onig_free_body(void **result)
{
  void **v1; // x19
  void *v2; // x0
  int v3; // w8
  __int64 v4; // x20
  __int64 i; // x21
  char *v6; // x25
  int v7; // w9
  __int64 v8; // x8
  void *v9; // x0
  bool v10; // zf
  void *v11; // x0
  void *v12; // x0
  void *v13; // x0
  void *v14; // x20
  void *v15; // x1

  if ( !result )
    return result;
  v1 = result;
  v2 = *result;
  if ( !v2 )
    goto LABEL_27;
  v3 = *((_DWORD *)v1 + 6);
  if ( v3 < 1 )
    goto LABEL_26;
  v4 = 0;
  for ( i = 0; i < v3; ++i )
  {
    v6 = (char *)*v1;
    v7 = *((_DWORD *)v1[1] + i);
    if ( v7 > 13 )
    {
      if ( (unsigned int)v7 > 0x32 )
        goto LABEL_15;
      if ( ((1LL << v7) & 0x7E00000000000LL) != 0 )
      {
        if ( *(_DWORD *)&v6[v4 + 16] == 1 )
          goto LABEL_15;
      }
      else if ( ((1LL << v7) & 0x6C000) == 0 )
      {
        if ( ((1LL << v7) & 0x90000) == 0 )
          goto LABEL_15;
        free(*(void **)&v6[v4 + 8]);
        v8 = 16;
        goto LABEL_13;
      }
      v8 = 8;
LABEL_13:
      v9 = *(void **)&v6[v8 + v4];
LABEL_14:
      free(v9);
      v3 = *((_DWORD *)v1 + 6);
      goto LABEL_15;
    }
    v10 = (unsigned int)(v7 - 11) < 2 || v7 == 7;
    if ( v10 || v7 == 13 )
    {
      v9 = *(void **)&v6[v4 + 8];
      if ( v1[4] > v9 || v1[5] <= v9 )
        goto LABEL_14;
    }
LABEL_15:
    v4 += 24;
  }
  v2 = *v1;
LABEL_26:
  free(v2);
  free(v1[1]);
  *(_OWORD *)v1 = 0u;
  *((_OWORD *)v1 + 1) = 0u;
LABEL_27:
  v11 = v1[4];
  if ( v11 )
  {
    free(v11);
    v1[4] = 0;
    v1[5] = 0;
  }
  v12 = v1[20];
  if ( v12 )
    free(v12);
  v13 = v1[11];
  if ( v13 )
    free(v13);
  v14 = v1[56];
  if ( v14 )
  {
    if ( *(_QWORD *)v14 )
      free(*(void **)v14);
    if ( *((_QWORD *)v14 + 2) )
      onig_callout_tag_table_free();
    v15 = (void *)*((_QWORD *)v14 + 4);
    if ( v15 )
      onig_free_reg_callout_list(*((_DWORD *)v14 + 6), v15);
    free(v14);
    v1[56] = 0;
  }
  return (void **)onig_names_free(v1);
}
