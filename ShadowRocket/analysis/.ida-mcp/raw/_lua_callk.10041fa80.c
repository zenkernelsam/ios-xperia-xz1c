// _lua_callk @ 0x10041fa80
__int64 __fastcall lua_callk(__int64 a1, int a2, __int64 a3, __int64 a4, __int64 a5)
{
  int v5; // w20
  __int64 v7; // x1
  __int64 v8; // x3
  __int64 result; // x0
  __int64 v10; // x8
  unsigned __int64 v11; // x9

  v5 = a3;
  v7 = *(_QWORD *)(a1 + 16) + 16LL * ~a2;
  if ( a5 && !*(_WORD *)(a1 + 196) )
  {
    *(_QWORD *)(*(_QWORD *)(a1 + 32) + 32LL) = a5;
    *(_QWORD *)(*(_QWORD *)(a1 + 32) + 48LL) = a4;
    v8 = 1;
  }
  else
  {
    v8 = 0;
  }
  result = luaD_call(a1, v7, a3, v8);
  if ( v5 == -1 )
  {
    v10 = *(_QWORD *)(a1 + 32);
    v11 = *(_QWORD *)(a1 + 16);
    if ( *(_QWORD *)(v10 + 8) < v11 )
      *(_QWORD *)(v10 + 8) = v11;
  }
  return result;
}
