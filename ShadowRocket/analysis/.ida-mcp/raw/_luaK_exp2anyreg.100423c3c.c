// _luaK_exp2anyreg @ 0x100423c3c
__int64 __fastcall luaK_exp2anyreg(__int64 a1, int *a2)
{
  unsigned int *v4; // x21
  __int64 v5; // x2

  luaK_dischargevars(a1, a2);
  if ( *a2 != 7 )
  {
LABEL_4:
    luaK_exp2nextreg(a1, a2);
    v4 = (unsigned int *)(a2 + 2);
    return *v4;
  }
  v4 = (unsigned int *)(a2 + 2);
  if ( a2[4] != a2[5] )
  {
    v5 = *v4;
    if ( (int)v5 >= *(unsigned __int8 *)(a1 + 58) )
    {
      sub_100423AE8(a1, a2, v5);
      return *v4;
    }
    goto LABEL_4;
  }
  return *v4;
}
