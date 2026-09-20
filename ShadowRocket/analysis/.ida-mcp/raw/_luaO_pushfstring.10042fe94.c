// _luaO_pushfstring @ 0x10042fe94
__int64 luaO_pushfstring(__int64 a1, char *a2, ...)
{
  va_list va; // [xsp+20h] [xbp+10h] BYREF

  va_start(va, a2);
  return luaO_pushvfstring(a1, a2, (__int64 *)va);
}
