// _luaG_errormsg @ 0x100426f74
__int64 __fastcall luaG_errormsg(_QWORD *a1)
{
  __int64 v2; // x8
  __int64 v3; // x9
  __int64 v4; // x8
  __int64 v5; // x0

  v2 = a1[22];
  if ( v2 )
  {
    v3 = a1[7];
    *(_OWORD *)a1[2] = *(_OWORD *)(a1[2] - 16LL);
    *(_OWORD *)(a1[2] - 16LL) = *(_OWORD *)(v3 + v2);
    v4 = a1[2];
    a1[2] = v4 + 16;
    luaD_call(a1, v4 - 16, 1, 0);
  }
  v5 = luaD_throw(a1, 2);
  return luaG_traceexec(v5);
}
