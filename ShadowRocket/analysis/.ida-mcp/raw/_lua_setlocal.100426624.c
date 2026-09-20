// _lua_setlocal @ 0x100426624
__int64 __fastcall lua_setlocal(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 *v4; // x8
  __int64 v5; // x9
  __int64 v6; // x10
  __int64 result; // x0
  __int64 *v8; // x8
  __int64 v9; // x9
  __int64 v10; // x10
  _OWORD *v11; // [xsp+8h] [xbp-18h] BYREF

  v11 = 0;
  if ( *(_BYTE *)(a1 + 10) == 1 )
  {
    v4 = *(__int64 **)(a1 + 32);
    v5 = *v4;
    v6 = *(_QWORD *)(a1 + 56);
    *v4 = v6 + v4[7];
    v4[7] = v5 - v6;
  }
  result = sub_100426510(a1, *(_QWORD *)(a2 + 120), a3, &v11);
  if ( result )
  {
    *v11 = *(_OWORD *)(*(_QWORD *)(a1 + 16) - 16LL);
    *(_QWORD *)(a1 + 16) -= 16LL;
  }
  if ( *(_BYTE *)(a1 + 10) == 1 )
  {
    v8 = *(__int64 **)(a1 + 32);
    v9 = *v8;
    v10 = *(_QWORD *)(a1 + 56);
    *v8 = v10 + v8[7];
    v8[7] = v9 - v10;
  }
  return result;
}
