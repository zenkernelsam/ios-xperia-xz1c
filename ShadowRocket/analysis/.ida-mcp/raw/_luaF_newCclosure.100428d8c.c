// _luaF_newCclosure @ 0x100428d8c
__int64 __fastcall luaF_newCclosure(__int64 a1, int a2)
{
  char v2; // w19
  __int64 result; // x0

  v2 = a2;
  result = luaC_newobj(a1, 38, 16 * a2 + 32);
  *(_BYTE *)(result + 10) = v2;
  return result;
}
