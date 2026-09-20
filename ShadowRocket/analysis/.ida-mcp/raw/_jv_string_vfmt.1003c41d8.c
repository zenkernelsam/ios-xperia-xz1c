// _jv_string_vfmt @ 0x1003c41d8
__int64 __fastcall jv_string_vfmt(const char *a1, va_list a2)
{
  int i; // w22
  char *v4; // x20
  __int64 v5; // x0
  int v6; // w21
  int v7; // w8
  __int64 v8; // x19

  for ( i = 1024; ; i = 2 * v7 )
  {
    v4 = (char *)jv_mem_alloc(i);
    v5 = vsnprintf(v4, i, a1, a2);
    v6 = v5;
    if ( (v5 & 0x80000000) == 0 && (int)v5 < i )
      break;
    jv_mem_free(v4);
    if ( v6 <= 0 )
      v7 = i;
    else
      v7 = v6;
  }
  v8 = jv_string_sized(v4, v5);
  jv_mem_free(v4);
  return v8;
}
