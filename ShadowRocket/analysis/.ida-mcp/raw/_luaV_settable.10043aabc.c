// _luaV_settable @ 0x10043aabc
void __fastcall luaV_settable(_QWORD *a1, __int64 a2, __int64 *a3, __int64 a4)
{
  __int64 v4; // x23
  __int64 *v5; // x24
  __int64 *v8; // x22
  int v10; // w8
  int v11; // w25
  __int64 v12; // x0
  __int64 *v13; // x0
  __int64 *v14; // x1
  __int64 *v15; // x0
  __int64 v16; // x0
  __int64 v17; // x1
  __int64 v18; // x2

  v8 = (__int64 *)a2;
  v10 = *(_DWORD *)(a2 + 8);
  v11 = 2000;
  do
  {
    if ( v10 == 69 )
    {
      v4 = *v8;
      v5 = luaH_get(*v8, a3);
      if ( *((_DWORD *)v5 + 2) )
        goto LABEL_15;
      v12 = *(_QWORD *)(v4 + 40);
      if ( !v12 )
        goto LABEL_13;
      if ( (*(_BYTE *)(v12 + 10) & 2) != 0 )
        goto LABEL_13;
      v13 = luaT_gettm(v12, 1, *(_QWORD *)(a1[3] + 256LL));
      if ( !v13 )
        goto LABEL_13;
      v14 = v13;
      v10 = *((_DWORD *)v13 + 2);
    }
    else
    {
      v15 = luaT_gettmbyobj((__int64)a1, v8, 1u);
      v10 = *((_DWORD *)v15 + 2);
      if ( !v10 )
      {
        v16 = luaG_typeerror((__int64)a1, (__int64)v8, "index");
        luaV_lessthan(v16, v17, v18);
        return;
      }
      v14 = v15;
    }
    if ( (v10 & 0xF) == 6 )
    {
      luaT_callTM(a1, v14, v8, a3, (_OWORD *)a4, 0);
      return;
    }
    v8 = v14;
    --v11;
  }
  while ( v11 );
  luaG_runerror((__int64)a1, "settable chain too long; possible loop");
LABEL_13:
  if ( v5 == &luaO_nilobject_ )
    v5 = luaH_newkey((__int64)a1, v4, a3);
LABEL_15:
  *(_OWORD *)v5 = *(_OWORD *)a4;
  *(_BYTE *)(v4 + 10) = 0;
  if ( (*(_BYTE *)(a4 + 8) & 0x40) != 0 && (*(_BYTE *)(v4 + 9) & 4) != 0 && (*(_BYTE *)(*(_QWORD *)a4 + 9LL) & 3) != 0 )
    luaC_barrierback_((__int64)a1, v4);
}
