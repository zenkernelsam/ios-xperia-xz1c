// _luaZ_openspace @ 0x10043d054
__int64 __fastcall luaZ_openspace(__int64 a1, __int64 *a2, unsigned __int64 a3)
{
  unsigned __int64 v5; // x2
  __int64 v6; // x1
  __int64 v7; // x20

  v5 = a2[2];
  v6 = *a2;
  if ( v5 < a3 )
  {
    if ( a3 <= 0x20 )
      v7 = 32;
    else
      v7 = a3;
    v6 = luaM_realloc_(a1, v6, v5, v7);
    *a2 = v6;
    a2[2] = v7;
  }
  return v6;
}
