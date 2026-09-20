// _jv_dump_string_trunc @ 0x1003ce91c
char *__fastcall jv_dump_string_trunc(__int64 a1, __int64 a2, char *a3, size_t a4)
{
  __int64 v6; // x0
  unsigned __int8 v7; // w20
  __int64 v8; // x1
  _QWORD *v9; // x21
  const char *v10; // x24
  size_t v11; // x23
  size_t v12; // x8
  __int64 v13; // x0
  __int64 v14; // x8

  v6 = jv_dump_string(a1, a2, 0);
  v7 = v6;
  v9 = (_QWORD *)v8;
  v10 = (const char *)jv_string_value(v6, v8);
  v11 = strlen(v10);
  strncpy(a3, v10, a4);
  v12 = a4 - 1;
  if ( a4 < 4 || v11 <= v12 )
  {
    a3[v12] = 0;
  }
  else
  {
    v13 = jvp_utf8_backtrack(&a3[a4 - 4], a3, 0);
    v14 = v13 - (_QWORD)a3 + 4;
    if ( !v13 )
      v14 = a4;
    *(_DWORD *)&a3[v14 - 4] = 3026478;
  }
  jv_free(v7, v9);
  return a3;
}
