// _luaK_exp2val @ 0x100423cd8
__int64 __fastcall luaK_exp2val(__int64 result, int *a2)
{
  if ( a2[4] == a2[5] )
    return luaK_dischargevars(result, a2);
  else
    return luaK_exp2anyreg(result, a2);
}
