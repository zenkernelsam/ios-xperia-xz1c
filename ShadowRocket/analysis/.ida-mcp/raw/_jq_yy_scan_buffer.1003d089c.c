// _jq_yy_scan_buffer @ 0x1003d089c
_QWORD *__fastcall jq_yy_scan_buffer(__int64 a1, unsigned __int64 a2, __int64 a3)
{
  unsigned __int64 v3; // x22
  _QWORD *v5; // x20
  _QWORD *v8; // x0

  v3 = a2 - 2;
  if ( a2 < 2 || *(_BYTE *)(a1 + v3) || *(_BYTE *)(a1 + a2 - 1) )
    return 0;
  v8 = jv_mem_alloc(0x40u);
  if ( !v8 )
    sub_1003D0440("out of dynamic memory in yy_scan_buffer()");
  v5 = v8;
  v8[1] = a1;
  v8[2] = a1;
  *v8 = 0;
  *((_DWORD *)v8 + 6) = v3;
  *((_DWORD *)v8 + 7) = v3;
  v8[4] = 0;
  *((_DWORD *)v8 + 10) = 1;
  *(_QWORD *)((char *)v8 + 52) = 0;
  jq_yy_switch_to_buffer((__int64)v8, a3);
  return v5;
}
