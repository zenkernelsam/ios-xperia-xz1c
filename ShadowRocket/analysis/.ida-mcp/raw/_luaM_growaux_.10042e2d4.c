// _luaM_growaux_ @ 0x10042e2d4
__int64 __fastcall luaM_growaux_(__int64 a1, __int64 a2, int *a3, __int64 a4, int a5, const char *a6)
{
  __int64 v7; // x8
  int v8; // w20
  __int64 result; // x0
  __int64 v10; // x0
  __int64 v11; // x1
  __int64 v12; // x2
  __int64 v13; // x3

  v7 = *a3;
  if ( (int)v7 < a5 / 2 )
  {
    if ( 2 * (int)v7 <= 4 )
      v8 = 4;
    else
      v8 = 2 * v7;
    goto LABEL_6;
  }
  v8 = a5;
  if ( (int)v7 < a5 )
  {
LABEL_6:
    result = luaM_realloc_(a1, a2, v7 * a4, v8 * a4);
    *a3 = v8;
    return result;
  }
  v10 = luaG_runerror(a1, "too many %s (limit is %d)", a6, a5);
  return luaM_realloc_(v10, v11, v12, v13);
}
