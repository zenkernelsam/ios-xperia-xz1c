// _luaD_growstack @ 0x100427790
__int64 __fastcall luaD_growstack(__int64 a1, int a2)
{
  int v2; // w8
  int v3; // w9
  int v4; // w10
  int v5; // w9
  int v6; // w1
  __int64 v8; // x19
  __int64 v9; // x0

  v2 = 999995;
  v3 = *(_DWORD *)(a1 + 184);
  if ( v3 > 1000000 )
  {
    a1 = luaD_throw(a1, 6);
    goto LABEL_10;
  }
  v4 = ((*(_QWORD *)(a1 + 16) - *(_QWORD *)(a1 + 56)) >> 4) + a2;
  if ( v4 > 999995 )
  {
LABEL_10:
    v8 = a1;
    luaD_reallocstack(a1, v2 + 205);
    v9 = luaG_runerror(v8, "stack overflow");
    return luaD_shrinkstack(v9);
  }
  v5 = 2 * v3;
  if ( v5 >= 1000000 )
    v5 = 1000000;
  if ( v5 <= v4 + 5 )
    v6 = v4 + 5;
  else
    v6 = v5;
  return luaD_reallocstack(a1, v6);
}
