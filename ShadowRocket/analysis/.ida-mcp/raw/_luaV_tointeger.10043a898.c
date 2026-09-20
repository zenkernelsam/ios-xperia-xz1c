// _luaV_tointeger @ 0x10043a898
bool __fastcall luaV_tointeger(double *a1, _QWORD *a2, int a3)
{
  int v6; // w8
  __int64 v7; // x0
  __int64 v8; // x8
  __int64 v9; // x8
  _BOOL8 result; // x0
  double v11; // d0
  _BYTE v12[16]; // [xsp+0h] [xbp-30h] BYREF

  while ( 1 )
  {
    v6 = *((_DWORD *)a1 + 2);
    if ( v6 == 19 )
    {
      *a2 = *(_QWORD *)a1;
      return 1;
    }
    if ( v6 == 3 )
      break;
    if ( ((_DWORD)a1[1] & 0xF) == 4 )
    {
      v7 = luaO_str2num((char *)(*(_QWORD *)a1 + 24LL), (__int64)v12);
      v8 = *(_QWORD *)a1;
      v9 = *(_BYTE *)(*(_QWORD *)a1 + 8LL) == 4 ? *(unsigned __int8 *)(v8 + 11) : *(_QWORD *)(v8 + 16);
      a1 = (double *)v12;
      if ( v7 == v9 + 1 )
        continue;
    }
    return 0;
  }
  v11 = floor(*a1);
  if ( *a1 != v11 )
  {
    if ( !a3 )
      return 0;
    if ( a3 > 1 )
      v11 = v11 + 1.0;
  }
  result = v11 < 9.22337204e18 && v11 >= -9.22337204e18;
  if ( result )
    *a2 = (__int64)v11;
  return result;
}
