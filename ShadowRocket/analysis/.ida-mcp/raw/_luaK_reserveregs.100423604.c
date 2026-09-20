// _luaK_reserveregs @ 0x100423604
__int64 __fastcall luaK_reserveregs(__int64 a1, int a2)
{
  char v2; // w19
  __int64 result; // x0

  v2 = a2;
  result = luaK_checkstack(a1, a2);
  *(_BYTE *)(a1 + 60) += v2;
  return result;
}
