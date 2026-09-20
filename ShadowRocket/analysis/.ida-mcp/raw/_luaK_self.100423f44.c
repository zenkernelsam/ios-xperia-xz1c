// _luaK_self @ 0x100423f44
__int64 __fastcall luaK_self(__int64 a1, int *a2, int *a3)
{
  int v6; // w22
  bool v7; // zf
  int v8; // w21
  int v9; // w0
  __int64 result; // x0
  int v11; // w8

  luaK_exp2anyreg(a1, a2);
  v6 = a2[2];
  v7 = *a2 == 7 && (a2[2] & 0x100) == 0;
  if ( v7 && v6 >= *(unsigned __int8 *)(a1 + 58) )
    --*(_BYTE *)(a1 + 60);
  a2[2] = *(unsigned __int8 *)(a1 + 60);
  *a2 = 7;
  luaK_checkstack(a1, 2);
  *(_BYTE *)(a1 + 60) += 2;
  v8 = a2[2];
  v9 = luaK_exp2RK(a1, a3);
  result = sub_100423464(a1, (v6 << 23) | (v8 << 6) | (v9 << 14) | 0xCu);
  if ( *a3 == 7 )
  {
    v11 = a3[2];
    if ( (v11 & 0x100) == 0 && v11 >= *(unsigned __int8 *)(a1 + 58) )
      --*(_BYTE *)(a1 + 60);
  }
  return result;
}
