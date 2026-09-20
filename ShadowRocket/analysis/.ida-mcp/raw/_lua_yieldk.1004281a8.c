// _lua_yieldk @ 0x1004281a8
__int64 __fastcall lua_yieldk(__int64 a1, int a2, __int64 a3, __int64 a4)
{
  __int64 v4; // x8
  __int64 v6; // x0
  __int64 v7; // x1
  __int64 v8; // x2
  __int64 v9; // x3
  __int64 v10; // x4

  if ( !*(_WORD *)(a1 + 196) )
  {
    v4 = *(_QWORD *)(a1 + 32);
    *(_BYTE *)(a1 + 10) = 1;
    *(_QWORD *)(v4 + 56) = *(_QWORD *)v4 - *(_QWORD *)(a1 + 56);
    if ( (*(_BYTE *)(v4 + 66) & 2) != 0 )
      return 0;
    goto LABEL_6;
  }
  if ( *(_QWORD *)(*(_QWORD *)(a1 + 24) + 224LL) == a1 )
  {
    a1 = luaG_runerror(a1, "attempt to yield from outside a coroutine");
LABEL_6:
    *(_QWORD *)(v4 + 32) = a4;
    if ( a4 )
      *(_QWORD *)(v4 + 48) = a3;
    *(_QWORD *)v4 = *(_QWORD *)(a1 + 16) - 16LL * a2 - 16;
    a1 = luaD_throw(a1, 1);
  }
  v6 = luaG_runerror(a1, "attempt to yield across a C-call boundary");
  return luaD_pcall(v6, v7, v8, v9, v10);
}
