// _luaX_lookahead @ 0x10042d0d0
__int64 __fastcall luaX_lookahead(__int64 a1)
{
  __int64 result; // x0

  result = sub_10042C554(a1, a1 + 40);
  *(_DWORD *)(a1 + 32) = result;
  return result;
}
