// _lua_setupvalue @ 0x100420164
__int64 __fastcall lua_setupvalue(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v5; // x0
  __int64 v6; // x20
  __int64 v7; // x8
  __int64 v8; // x1
  _BYTE *v9; // x8
  __int64 v11; // [xsp+8h] [xbp-28h] BYREF
  __int64 v12; // [xsp+10h] [xbp-20h] BYREF
  _OWORD *v13; // [xsp+18h] [xbp-18h] BYREF

  v12 = 0;
  v13 = 0;
  v11 = 0;
  v5 = sub_10041E7F8(a1, a2);
  v6 = sub_1004200B0(v5, a3, &v13, &v12, &v11);
  if ( v6 )
  {
    v7 = *(_QWORD *)(a1 + 16);
    *(_QWORD *)(a1 + 16) = v7 - 16;
    v8 = v12;
    *v13 = *(_OWORD *)(v7 - 16);
    if ( v8 )
    {
      v9 = *(_BYTE **)(a1 + 16);
      if ( (v9[8] & 0x40) != 0 && (*(_BYTE *)(v8 + 9) & 4) != 0 && (*(_BYTE *)(*(_QWORD *)v9 + 9LL) & 3) != 0 )
        luaC_barrier_(a1);
    }
    else if ( v11 && (*(_BYTE *)(*(_QWORD *)v11 + 8LL) & 0x40) != 0 && *(_QWORD *)v11 == v11 + 16 )
    {
      luaC_upvalbarrier_(a1);
    }
  }
  return v6;
}
