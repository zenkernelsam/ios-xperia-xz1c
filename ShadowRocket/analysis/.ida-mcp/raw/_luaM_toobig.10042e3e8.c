// _luaM_toobig @ 0x10042e3e8
__int64 __fastcall luaM_toobig(__int64 a1)
{
  __int64 v1; // x0

  v1 = luaG_runerror(a1, "memory allocation error: block too big");
  return luaopen_package(v1);
}
