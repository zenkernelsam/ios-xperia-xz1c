// _luaK_indexed @ 0x100424278
__int64 __fastcall luaK_indexed(__int64 a1, __int64 a2, int *a3)
{
  __int64 result; // x0
  char v5; // w8

  *(_BYTE *)(a2 + 10) = *(_DWORD *)(a2 + 8);
  result = luaK_exp2RK(a1, a3);
  *(_WORD *)(a2 + 8) = result;
  if ( *(_DWORD *)a2 == 9 )
    v5 = 9;
  else
    v5 = 8;
  *(_BYTE *)(a2 + 11) = v5;
  *(_DWORD *)a2 = 10;
  return result;
}
