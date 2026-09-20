// _luaK_setlist @ 0x100424a3c
__int64 __fastcall luaK_setlist(__int64 a1, int a2, int a3, int a4)
{
  char v4; // w20
  int v6; // w21
  int v7; // w9
  int v8; // w8
  __int64 v9; // x1
  __int64 result; // x0

  v4 = a2;
  v6 = (a3 - 1) / 50 + 1;
  v7 = a4 << 23;
  v8 = a2 << 6;
  if ( a4 == -1 )
    v7 = 0;
  if ( a3 > 25550 )
  {
    sub_100423464(a1, v8 | v7 | 0x2Bu);
    v9 = (v6 << 6) | 0x2Eu;
  }
  else
  {
    v9 = v7 | (v6 << 14) | v8 | 0x2Bu;
  }
  result = sub_100423464(a1, v9);
  *(_BYTE *)(a1 + 60) = v4 + 1;
  return result;
}
