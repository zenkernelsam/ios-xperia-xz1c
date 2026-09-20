// _jv_string_empty @ 0x1003c3458
__int64 __fastcall jv_string_empty(unsigned int a1)
{
  size_t v2; // x20
  _DWORD *v3; // x0
  _DWORD *v4; // x22

  v2 = a1;
  v3 = (_DWORD *)jv_mem_alloc(a1 + 17LL);
  *v3 = 1;
  v3[2] = 0;
  v3[3] = a1;
  v4 = v3 + 4;
  bzero(v3 + 4, v2);
  *((_BYTE *)v4 + a1) = 0;
  return 133;
}
