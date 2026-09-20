// _luaK_exp2anyregup @ 0x100423cb8
__int64 __fastcall luaK_exp2anyregup(__int64 a1, int *a2)
{
  if ( *a2 != 9 || a2[4] != a2[5] )
    return luaK_exp2anyreg(a1, a2);
  return a1;
}
