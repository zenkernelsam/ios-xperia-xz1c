// _luaS_newudata @ 0x100434318
__int64 __fastcall luaS_newudata(__int64 a1, unsigned __int64 a2)
{
  __int64 result; // x0
  __int64 v4; // x0

  if ( a2 >= 0x7FFFFFFFFFFFFFD8LL )
  {
    v4 = luaM_toobig(a1);
    return luaopen_string(v4);
  }
  else
  {
    result = luaC_newobj(a1, 7, a2 + 40);
    *(_QWORD *)(result + 16) = 0;
    *(_QWORD *)(result + 24) = a2;
    *(_QWORD *)(result + 32) = 0;
    *(_BYTE *)(result + 10) = 0;
  }
  return result;
}
