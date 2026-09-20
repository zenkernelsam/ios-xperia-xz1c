// _block_has_only_binders_and_imports @ 0x1003b88cc
__int64 __fastcall block_has_only_binders_and_imports(__int64 *a1, __int64 a2, int a3)
{
  __int64 *v3; // x19
  int v4; // w20

  if ( !a1 )
    return 1;
  v3 = a1;
  v4 = a3 | 0x400;
  while ( (v4 & ~*((_DWORD *)opcode_describe(*((_DWORD *)v3 + 4)) + 4)) == 0
       || (unsigned int)(*((_DWORD *)v3 + 4) - 37) <= 1 )
  {
    v3 = (__int64 *)*v3;
    if ( !v3 )
      return 1;
  }
  return 0;
}
