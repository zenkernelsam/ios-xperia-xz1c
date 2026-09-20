// _onig_st_init_table_with_size @ 0x1003eefd8
_QWORD *__fastcall onig_st_init_table_with_size(__int64 a1, int a2)
{
  __int64 v3; // x8
  int i; // w9
  __int64 v5; // x21
  _QWORD *v6; // x0
  _QWORD *v7; // x20
  void *v8; // x0

  v3 = 0;
  for ( i = 8; i <= a2; i *= 2 )
  {
    v3 += 8;
    if ( (_DWORD)v3 == 232 )
      return 0;
  }
  v5 = *(_QWORD *)((char *)&unk_100612940 + v3);
  if ( (int)v5 < 1 )
    return 0;
  v6 = malloc(0x18u);
  v7 = v6;
  if ( v6 )
  {
    *v6 = a1;
    *((_DWORD *)v6 + 2) = v5;
    *((_DWORD *)v6 + 3) = 0;
    v8 = calloc(v5 & 0x7FFFFFFF, 8u);
    v7[2] = v8;
    if ( !v8 )
    {
      free(v7);
      return 0;
    }
  }
  return v7;
}
