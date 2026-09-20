// _luaU_undump @ 0x100439650
__int64 __fastcall luaU_undump(__int64 a1, __int64 a2, __int64 a3, const char *a4)
{
  int v5; // w8
  __int64 v6; // x20
  __int64 v7; // x8
  __int64 v8; // x8
  __int64 v9; // x0
  const char *v11; // x1
  __int64 v12; // x0
  _QWORD v13[4]; // [xsp+8h] [xbp-38h] BYREF
  double v14; // [xsp+28h] [xbp-18h] BYREF

  v5 = *(unsigned __int8 *)a4;
  if ( v5 == 27 )
  {
    a4 = "binary string";
  }
  else if ( v5 == 64 || v5 == 61 )
  {
    ++a4;
  }
  v13[0] = a1;
  v13[1] = a2;
  v13[2] = a3;
  v13[3] = a4;
  sub_100439DE8((int)v13, "Lua");
  sub_100439F28(v13, &v14, 1);
  if ( LOBYTE(v14) != 83 )
  {
    v11 = "version mismatch in";
LABEL_17:
    v12 = sub_100439E84(v13, v11);
    return sub_100439860(v12);
  }
  sub_100439F28(v13, &v14, 1);
  if ( LOBYTE(v14) )
  {
    v11 = "format mismatch in";
    goto LABEL_17;
  }
  sub_100439DE8((int)v13, "\x19\x93\r\n\x1A\n");
  sub_100439EBC(v13, 4, "int");
  sub_100439EBC(v13, 8, "size_t");
  sub_100439EBC(v13, 4, "Instruction");
  sub_100439EBC(v13, 8, "lua_Integer");
  sub_100439EBC(v13, 8, "lua_Number");
  sub_100439F28(v13, &v14, 8);
  if ( *(_QWORD *)&v14 != 22136 )
  {
    v11 = "endianness mismatch in";
    goto LABEL_17;
  }
  sub_100439F28(v13, &v14, 8);
  if ( v14 != 370.5 )
  {
    v11 = "float format mismatch in";
    goto LABEL_17;
  }
  sub_100439F28(v13, &v14, 1);
  v6 = luaF_newLclosure(a1, LOBYTE(v14));
  v7 = *(_QWORD *)(a1 + 16);
  *(_QWORD *)v7 = v6;
  *(_DWORD *)(v7 + 8) = 70;
  v8 = *(_QWORD *)(a1 + 16) + 16LL;
  *(_QWORD *)(a1 + 16) = v8;
  if ( *(_QWORD *)(a1 + 48) - v8 <= 15 )
    luaD_growstack(a1, 0);
  luaF_newproto(a1);
  *(_QWORD *)(v6 + 24) = v9;
  sub_100439860(v13);
  return v6;
}
