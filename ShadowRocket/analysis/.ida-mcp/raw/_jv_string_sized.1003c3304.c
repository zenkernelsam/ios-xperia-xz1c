// _jv_string_sized @ 0x1003c3304
__int64 __fastcall jv_string_sized(char *a1, __int64 a2)
{
  _DWORD *v4; // x0
  _DWORD *v5; // x22

  if ( !(unsigned int)jvp_utf8_is_valid(a1, &a1[(int)a2]) )
    return sub_1003C3394(a1, a2);
  v4 = (_DWORD *)jv_mem_alloc((unsigned int)a2 + 17LL);
  v5 = v4;
  *v4 = 1;
  v4[2] = 2 * a2;
  v4[3] = a2;
  if ( a1 )
    memcpy(v4 + 4, a1, (unsigned int)a2);
  *((_BYTE *)v5 + (unsigned int)a2 + 16) = 0;
  return 133;
}
