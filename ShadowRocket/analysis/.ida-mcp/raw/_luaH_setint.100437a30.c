// _luaH_setint @ 0x100437a30
__n128 __fastcall luaH_setint(__int64 a1, __int64 a2, __int64 a3, __n128 *a4)
{
  __int64 *v8; // x0
  __n128 result; // q0
  __int64 v10; // [xsp+0h] [xbp-30h] BYREF
  int v11; // [xsp+8h] [xbp-28h]

  v8 = (__int64 *)luaH_getint(a2, a3);
  if ( v8 == &luaO_nilobject_ )
  {
    v10 = a3;
    v11 = 19;
    v8 = (__int64 *)luaH_newkey(a1, a2, &v10);
  }
  result = *a4;
  *(__n128 *)v8 = *a4;
  return result;
}
