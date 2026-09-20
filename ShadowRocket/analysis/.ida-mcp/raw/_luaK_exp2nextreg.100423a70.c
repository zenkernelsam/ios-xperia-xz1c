// _luaK_exp2nextreg @ 0x100423a70
__int64 __fastcall luaK_exp2nextreg(__int64 a1, int *a2)
{
  int v4; // w8
  unsigned __int8 v5; // w8

  luaK_dischargevars(a1, a2);
  if ( *a2 == 7 )
  {
    v4 = a2[2];
    if ( (v4 & 0x100) == 0 && v4 >= *(unsigned __int8 *)(a1 + 58) )
      --*(_BYTE *)(a1 + 60);
  }
  luaK_checkstack(a1, 1);
  v5 = *(_BYTE *)(a1 + 60) + 1;
  *(_BYTE *)(a1 + 60) = v5;
  return sub_100423AE8(a1, a2, (unsigned int)v5 - 1);
}
