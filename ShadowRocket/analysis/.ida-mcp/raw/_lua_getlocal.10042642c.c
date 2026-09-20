// _lua_getlocal @ 0x10042642c
__int64 __fastcall lua_getlocal(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 *v4; // x8
  __int64 v5; // x9
  __int64 v6; // x10
  __int64 result; // x0
  __int64 v8; // x8
  __int64 *v9; // x8
  __int64 v10; // x9
  __int64 v11; // x10
  _OWORD *v12; // [xsp+8h] [xbp-18h] BYREF

  if ( *(_BYTE *)(a1 + 10) == 1 )
  {
    v4 = *(__int64 **)(a1 + 32);
    v5 = *v4;
    v6 = *(_QWORD *)(a1 + 56);
    *v4 = v6 + v4[7];
    v4[7] = v5 - v6;
  }
  if ( a2 )
  {
    v12 = 0;
    result = sub_100426510(a1, *(_QWORD *)(a2 + 120), a3, &v12);
    if ( result )
    {
      *(_OWORD *)*(_QWORD *)(a1 + 16) = *v12;
      *(_QWORD *)(a1 + 16) += 16LL;
    }
  }
  else
  {
    v8 = *(_QWORD *)(a1 + 16);
    if ( *(_DWORD *)(v8 - 8) == 70 )
      result = luaF_getlocalname(*(_QWORD *)(*(_QWORD *)(v8 - 16) + 24LL), a3, 0);
    else
      result = 0;
  }
  if ( *(_BYTE *)(a1 + 10) == 1 )
  {
    v9 = *(__int64 **)(a1 + 32);
    v10 = *v9;
    v11 = *(_QWORD *)(a1 + 56);
    *v9 = v11 + v9[7];
    v9[7] = v10 - v11;
  }
  return result;
}
