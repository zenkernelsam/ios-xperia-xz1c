// _luaK_goiffalse @ 0x1004241e8
__int64 __fastcall luaK_goiffalse(_DWORD *a1, int *a2)
{
  int v4; // w8
  bool v5; // zf
  int v6; // w2
  int v7; // w2
  __int64 result; // x0

  luaK_dischargevars((__int64)a1, a2);
  v4 = *a2;
  v5 = *a2 == 1 || v4 == 3;
  v6 = -1;
  if ( !v5 )
  {
    if ( v4 == 11 )
      v6 = a2[2];
    else
      v6 = sub_100424114(a1, a2, 1);
  }
  luaK_concat((__int64)a1, a2 + 4, v6);
  v7 = a2[5];
  a1[9] = a1[8];
  result = luaK_concat((__int64)a1, a1 + 10, v7);
  a2[5] = -1;
  return result;
}
