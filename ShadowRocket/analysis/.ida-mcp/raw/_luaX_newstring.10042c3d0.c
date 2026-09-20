// _luaX_newstring @ 0x10042c3d0
__int64 __fastcall luaX_newstring(__int64 a1, void *a2, size_t a3)
{
  __int64 v4; // x19
  __int64 v5; // x20
  __int64 v6; // x8
  __int64 v7; // x0

  v4 = *(_QWORD *)(a1 + 56);
  v5 = luaS_newlstr(v4, a2, a3);
  v6 = *(_QWORD *)(v4 + 16);
  *(_QWORD *)(v4 + 16) = v6 + 16;
  *(_QWORD *)v6 = v5;
  *(_DWORD *)(v6 + 8) = *(unsigned __int8 *)(v5 + 8) | 0x40;
  v7 = luaH_set(v4, *(_QWORD *)(a1 + 80), *(_QWORD *)(v4 + 16) - 16LL);
  if ( *(_DWORD *)(v7 + 8) )
  {
    v5 = *(_QWORD *)(v7 + 16);
  }
  else
  {
    *(_DWORD *)v7 = 1;
    *(_DWORD *)(v7 + 8) = 1;
    if ( *(__int64 *)(*(_QWORD *)(v4 + 24) + 24LL) >= 1 )
      luaC_step(v4);
  }
  *(_QWORD *)(v4 + 16) -= 16LL;
  return v5;
}
