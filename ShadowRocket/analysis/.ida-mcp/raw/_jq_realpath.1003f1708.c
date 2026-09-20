// _jq_realpath @ 0x1003f1708
__int64 __fastcall jq_realpath(__int64 a1, _QWORD *a2)
{
  const char *v4; // x0
  int v5; // w0
  char *v6; // x21
  const char *v7; // x0
  char *v8; // x0
  char *v9; // x22
  __int64 v10; // x19

  v4 = (const char *)jv_string_value(a1, (__int64)a2);
  v5 = pathconf(v4, 5);
  if ( v5 < 1 )
    v6 = 0;
  else
    v6 = (char *)jv_mem_alloc(v5 & 0x7FFFFFFF);
  v7 = (const char *)jv_string_value(a1, (__int64)a2);
  v8 = realpath_DARWIN_EXTSN(v7, v6);
  if ( v8 )
  {
    v9 = v8;
    jv_free(a1, a2);
    v10 = jv_string(v9);
    free(v9);
    return v10;
  }
  else
  {
    free(v6);
    return a1;
  }
}
