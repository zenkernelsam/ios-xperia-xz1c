// _luaL_addlstring @ 0x10042122c
void *__fastcall luaL_addlstring(__int64 a1, const void *a2, unsigned __int64 a3)
{
  char *v6; // x0
  void *result; // x0

  v6 = luaL_prepbuffsize((const void **)a1, a3);
  result = memcpy(v6, a2, a3);
  *(_QWORD *)(a1 + 16) += a3;
  return result;
}
