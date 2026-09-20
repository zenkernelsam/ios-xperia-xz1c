// _jq_yy_scan_bytes @ 0x1003d0930
_QWORD *__fastcall jq_yy_scan_bytes(char *a1, int a2, __int64 a3)
{
  size_t v6; // x21
  _BYTE *v7; // x0
  __int64 v8; // x8
  _BYTE *v9; // x9
  char v10; // t1
  _QWORD *result; // x0

  v6 = a2 + 2;
  v7 = jv_mem_alloc(v6);
  if ( !v7 )
    sub_1003D0440("out of dynamic memory in yy_scan_bytes()");
  if ( a2 >= 1 )
  {
    v8 = (unsigned int)a2;
    v9 = v7;
    do
    {
      v10 = *a1++;
      *v9++ = v10;
      --v8;
    }
    while ( v8 );
  }
  *(_WORD *)&v7[a2] = 0;
  result = jq_yy_scan_buffer((__int64)v7, v6, a3);
  if ( !result )
    sub_1003D0440("bad buffer in yy_scan_bytes()");
  *((_DWORD *)result + 8) = 1;
  return result;
}
