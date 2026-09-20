// _luaK_goiftrue @ 0x100424020
__int64 __fastcall luaK_goiftrue(_DWORD *a1, int *a2)
{
  int v4; // w8
  bool v5; // zf
  int v6; // w2
  int v7; // w2
  __int64 result; // x0

  luaK_dischargevars((__int64)a1, a2);
  v4 = *a2;
  v5 = (unsigned int)(*a2 - 4) < 3 || v4 == 2;
  v6 = -1;
  if ( !v5 )
  {
    if ( v4 == 11 )
    {
      sub_1004240BC(a1, a2, 0xFFFFFFFFLL);
      v6 = a2[2];
    }
    else
    {
      v6 = sub_100424114(a1, a2, 0);
    }
  }
  luaK_concat((__int64)a1, a2 + 5, v6);
  v7 = a2[4];
  a1[9] = a1[8];
  result = luaK_concat((__int64)a1, a1 + 10, v7);
  a2[4] = -1;
  return result;
}
