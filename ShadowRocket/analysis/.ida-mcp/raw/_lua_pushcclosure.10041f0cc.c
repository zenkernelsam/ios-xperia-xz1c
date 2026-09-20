// _lua_pushcclosure @ 0x10041f0cc
__int64 __fastcall lua_pushcclosure(__int64 result, __int64 a2, __int64 a3)
{
  __int64 v4; // x19
  __int64 v6; // x8
  __int64 v7; // x9
  int v8; // w8
  __int64 v9; // x9

  v4 = result;
  if ( (_DWORD)a3 )
  {
    if ( *(__int64 *)(*(_QWORD *)(result + 24) + 24LL) >= 1 )
      luaC_step(result);
    result = luaF_newCclosure(v4, a3);
    *(_QWORD *)(result + 24) = a2;
    v6 = (int)a3;
    *(_QWORD *)(v4 + 16) -= 16LL * (int)a3;
    v7 = 16LL * (int)a3;
    do
    {
      *(_OWORD *)(result + v7 + 16) = *(_OWORD *)(*(_QWORD *)(v4 + 16) + v7 - 16);
      v7 -= 16;
      --v6;
    }
    while ( v6 );
    v8 = 102;
    a2 = result;
  }
  else
  {
    v8 = 22;
  }
  v9 = *(_QWORD *)(v4 + 16);
  *(_QWORD *)v9 = a2;
  *(_DWORD *)(v9 + 8) = v8;
  *(_QWORD *)(v4 + 16) += 16LL;
  return result;
}
