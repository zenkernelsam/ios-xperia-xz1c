// _luaL_addstring @ 0x100421278
void *__fastcall luaL_addstring(__int64 a1, char *__s)
{
  size_t v4; // x21
  char *v5; // x0
  void *result; // x0

  v4 = strlen(__s);
  v5 = luaL_prepbuffsize((const void **)a1, v4);
  result = memcpy(v5, __s, v4);
  *(_QWORD *)(a1 + 16) += v4;
  return result;
}
