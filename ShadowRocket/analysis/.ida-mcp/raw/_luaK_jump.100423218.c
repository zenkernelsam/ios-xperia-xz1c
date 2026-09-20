// _luaK_jump @ 0x100423218
__int64 __fastcall luaK_jump(__int64 a1)
{
  __int64 v2; // x20
  unsigned int v4; // [xsp+Ch] [xbp-14h] BYREF

  v2 = *(unsigned int *)(a1 + 40);
  *(_DWORD *)(a1 + 40) = -1;
  v4 = sub_100423464(a1, 2147450910);
  luaK_concat(a1, &v4, v2);
  return v4;
}
