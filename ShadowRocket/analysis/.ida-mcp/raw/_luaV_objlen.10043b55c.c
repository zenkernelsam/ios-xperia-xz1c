// _luaV_objlen @ 0x10043b55c
void __fastcall luaV_objlen(_QWORD *a1, __int64 a2, _DWORD *a3)
{
  int v5; // w8
  __int64 v7; // x22
  __int64 v8; // x0
  __int64 *v9; // x0
  __int64 v10; // x8
  __int64 v11; // x0

  v5 = a3[2] & 0x3F;
  switch ( v5 )
  {
    case 4:
      v10 = *(unsigned __int8 *)(*(_QWORD *)a3 + 11LL);
      goto LABEL_10;
    case 20:
      v10 = *(_QWORD *)(*(_QWORD *)a3 + 16LL);
      goto LABEL_10;
    case 5:
      v7 = *(_QWORD *)a3;
      v8 = *(_QWORD *)(*(_QWORD *)a3 + 40LL);
      if ( !v8 || (*(_BYTE *)(v8 + 10) & 0x10) != 0 || (v9 = luaT_gettm(v8, 4, *(_QWORD *)(a1[3] + 280LL))) == 0 )
      {
        v10 = (int)luaH_getn(v7);
LABEL_10:
        *(_QWORD *)a2 = v10;
        *(_DWORD *)(a2 + 8) = 19;
        return;
      }
      goto LABEL_12;
  }
  v9 = luaT_gettmbyobj((__int64)a1, a3, 4u);
  if ( *((_DWORD *)v9 + 2) )
  {
LABEL_12:
    luaT_callTM(a1, v9, a3, a3, (_OWORD *)a2, 1);
    return;
  }
  v11 = luaG_typeerror((__int64)a1, (__int64)a3, "get length of");
  luaV_div(v11);
}
