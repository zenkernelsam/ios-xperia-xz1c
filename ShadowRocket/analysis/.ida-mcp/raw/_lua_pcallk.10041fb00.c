// _lua_pcallk @ 0x10041fb00
__int64 __fastcall lua_pcallk(__int64 a1, int a2, __int64 a3, __int64 a4, __int64 a5, __int64 a6)
{
  __int64 v11; // x4
  __int64 v12; // x1
  __int64 result; // x0
  __int64 v14; // x23
  __int64 v15; // x8
  unsigned __int64 v16; // x9
  __int64 v17; // [xsp+0h] [xbp-40h] BYREF
  int v18; // [xsp+8h] [xbp-38h]

  if ( (_DWORD)a4 )
    v11 = sub_10041E7F8(a1, a4) - *(_QWORD *)(a1 + 56);
  else
    v11 = 0;
  v12 = *(_QWORD *)(a1 + 16) + 16LL * ~a2;
  v17 = v12;
  if ( a6 && !*(_WORD *)(a1 + 196) )
  {
    v14 = *(_QWORD *)(a1 + 32);
    *(_QWORD *)(v14 + 32) = a6;
    *(_QWORD *)(v14 + 48) = a5;
    *(_QWORD *)(v14 + 56) = v12 - *(_QWORD *)(a1 + 56);
    *(_QWORD *)(v14 + 40) = *(_QWORD *)(a1 + 176);
    *(_QWORD *)(a1 + 176) = v11;
    *(_BYTE *)(v14 + 66) = *(_BYTE *)(a1 + 201) | *(_BYTE *)(v14 + 66) & 0xFE | 0x10;
    luaD_call(a1, v12, a3, 1);
    result = 0;
    *(_BYTE *)(v14 + 66) &= ~0x10u;
    *(_QWORD *)(a1 + 176) = *(_QWORD *)(v14 + 40);
  }
  else
  {
    v18 = a3;
    result = luaD_pcall(a1, sub_10041FC28, &v17, v12 - *(_QWORD *)(a1 + 56), v11);
  }
  if ( (_DWORD)a3 == -1 )
  {
    v15 = *(_QWORD *)(a1 + 32);
    v16 = *(_QWORD *)(a1 + 16);
    if ( *(_QWORD *)(v15 + 8) < v16 )
      *(_QWORD *)(v15 + 8) = v16;
  }
  return result;
}
