// _luaK_patchlist @ 0x1004232ec
__int64 __fastcall luaK_patchlist(_DWORD *a1, int a2, int a3)
{
  if ( a1[8] != a3 )
    return sub_100423330();
  a1[9] = a3;
  return luaK_concat((__int64)a1, a1 + 10, a2);
}
