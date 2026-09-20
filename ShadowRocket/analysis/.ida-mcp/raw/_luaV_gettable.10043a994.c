// _luaV_gettable @ 0x10043a994
void __fastcall luaV_gettable(_QWORD *a1, __int64 a2, __int64 *a3, _OWORD *a4)
{
  __int64 *v4; // x23
  __int64 *v7; // x22
  int v9; // w8
  int v10; // w25
  __int64 v11; // x24
  __int64 v12; // x0
  __int64 *v13; // x0
  __int64 *v14; // x1
  __int64 *v15; // x0
  __int64 v16; // x0
  __int64 v17; // x1
  __int64 v18; // x2
  __int64 v19; // x3

  v7 = (__int64 *)a2;
  v9 = *(_DWORD *)(a2 + 8);
  v10 = 2000;
  while ( v9 == 69 )
  {
    v11 = *v7;
    v4 = luaH_get(*v7, a3);
    if ( *((_DWORD *)v4 + 2) )
      goto LABEL_13;
    v12 = *(_QWORD *)(v11 + 40);
    if ( !v12 )
      goto LABEL_13;
    if ( (*(_BYTE *)(v12 + 10) & 1) != 0 )
      goto LABEL_13;
    v13 = luaT_gettm(v12, 0, *(_QWORD *)(a1[3] + 248LL));
    if ( !v13 )
      goto LABEL_13;
    v14 = v13;
    v9 = *((_DWORD *)v13 + 2);
LABEL_10:
    if ( (v9 & 0xF) == 6 )
    {
      luaT_callTM(a1, v14, v7, a3, a4, 1);
      return;
    }
    v7 = v14;
    if ( !--v10 )
    {
      luaG_runerror((__int64)a1, "gettable chain too long; possible loop");
LABEL_13:
      *a4 = *(_OWORD *)v4;
      return;
    }
  }
  v15 = luaT_gettmbyobj((__int64)a1, v7, 0);
  v9 = *((_DWORD *)v15 + 2);
  if ( v9 )
  {
    v14 = v15;
    goto LABEL_10;
  }
  v16 = luaG_typeerror((__int64)a1, (__int64)v7, "index");
  luaV_settable(v16, v17, v18, v19);
}
