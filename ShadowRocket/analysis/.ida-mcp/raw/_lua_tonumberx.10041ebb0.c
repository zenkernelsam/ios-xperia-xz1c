// _lua_tonumberx @ 0x10041ebb0
double __fastcall lua_tonumberx(__int64 a1, __int64 a2, int *a3)
{
  __int64 v4; // x0
  int v5; // w0
  double v7; // [xsp+8h] [xbp-18h]

  v4 = sub_10041E7F8(a1, a2);
  if ( *(_DWORD *)(v4 + 8) == 3 )
  {
    v7 = *(double *)v4;
    v5 = 1;
  }
  else
  {
    v5 = luaV_tonumber_();
    if ( !v5 )
      v7 = 0.0;
  }
  if ( a3 )
    *a3 = v5;
  return v7;
}
