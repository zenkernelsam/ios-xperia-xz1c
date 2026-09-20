// _luaD_shrinkstack @ 0x100427820
__int64 __fastcall luaD_shrinkstack(__int64 a1)
{
  unsigned __int64 v2; // x8
  __int64 v3; // x9
  unsigned __int64 v4; // x10
  unsigned __int64 v5; // x21
  int v6; // w9
  int v7; // w22
  __int64 result; // x0

  v2 = *(_QWORD *)(a1 + 16);
  v3 = *(_QWORD *)(a1 + 32);
  while ( v3 )
  {
    v4 = *(_QWORD *)(v3 + 8);
    v3 = *(_QWORD *)(v3 + 16);
    if ( v2 < v4 )
      v2 = v4;
  }
  v5 = (v2 - *(_QWORD *)(a1 + 56)) >> 4;
  v6 = v5 + 8;
  if ( (int)v5 >= -1 )
    v6 = v5 + 1;
  if ( (int)v5 + 1 + (v6 >> 3) >= 999990 )
    v7 = 999990;
  else
    v7 = v5 + 1 + (v6 >> 3);
  if ( *(int *)(a1 + 184) <= 1000000 )
    result = luaE_shrinkCI();
  else
    result = luaE_freeCI();
  if ( (int)v5 <= 999999 && v7 + 10 < *(_DWORD *)(a1 + 184) )
    return luaD_reallocstack(a1, v7 + 10);
  return result;
}
