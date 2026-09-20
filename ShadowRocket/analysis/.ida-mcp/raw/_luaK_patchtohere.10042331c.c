// _luaK_patchtohere @ 0x10042331c
__int64 __fastcall luaK_patchtohere(_DWORD *a1, int a2)
{
  a1[9] = a1[8];
  return luaK_concat((__int64)a1, a1 + 10, a2);
}
