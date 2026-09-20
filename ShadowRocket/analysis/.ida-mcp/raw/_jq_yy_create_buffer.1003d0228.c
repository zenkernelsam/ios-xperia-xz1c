// _jq_yy_create_buffer @ 0x1003d0228
_DWORD *__fastcall jq_yy_create_buffer(__int64 a1, int a2, __int64 a3)
{
  _DWORD *v6; // x0
  _DWORD *v7; // x21
  void *v8; // x0

  v6 = jv_mem_alloc(0x40u);
  if ( !v6 || (v7 = v6, v6[6] = a2, v8 = jv_mem_alloc(a2 + 2), (*((_QWORD *)v7 + 1) = v8) == 0) )
    sub_1003D0440("out of dynamic memory in yy_create_buffer()");
  v7[8] = 1;
  sub_1003D05E4(v7, a1, a3);
  return v7;
}
