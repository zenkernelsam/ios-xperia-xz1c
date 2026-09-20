// _luaL_buffinitsize @ 0x100421418
char *__fastcall luaL_buffinitsize(__int64 a1, __int64 a2, unsigned __int64 a3)
{
  *(_QWORD *)(a2 + 24) = a1;
  *(_QWORD *)a2 = a2 + 32;
  *(_OWORD *)(a2 + 8) = xmmword_100664510;
  return luaL_prepbuffsize((const void **)a2, a3);
}
