// _luaH_resizearray @ 0x100437b0c
_OWORD *__fastcall luaH_resizearray(__int64 a1, __int64 a2, unsigned int a3)
{
  __int64 v3; // x3

  if ( *(_UNKNOWN **)(a2 + 24) == &unk_1006648F0 )
    v3 = 0;
  else
    v3 = (unsigned int)(1 << *(_BYTE *)(a2 + 11));
  return luaH_resize(a1, a2, a3, v3);
}
