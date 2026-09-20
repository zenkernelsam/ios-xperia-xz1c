// _luaD_hook @ 0x1004278e0
__int64 __fastcall luaD_hook(__int64 result, int a2, int a3)
{
  __int64 (__fastcall *v3)(__int64, _DWORD *); // x21
  __int64 v4; // x19
  __int64 v5; // x20
  __int64 v6; // x8
  __int64 v7; // x9
  __int64 v8; // x10
  __int64 v9; // x22
  __int64 v10; // x23
  __int64 v11; // x8
  _DWORD v12[30]; // [xsp+8h] [xbp-B8h] BYREF
  __int64 v13; // [xsp+80h] [xbp-40h]

  v3 = *(__int64 (__fastcall **)(__int64, _DWORD *))(result + 168);
  if ( v3 )
  {
    v4 = result;
    if ( *(_BYTE *)(result + 201) )
    {
      v5 = *(_QWORD *)(result + 32);
      v6 = *(_QWORD *)(result + 16);
      v8 = *(_QWORD *)(result + 48);
      v7 = *(_QWORD *)(result + 56);
      v9 = v6 - v7;
      v10 = *(_QWORD *)(v5 + 8) - v7;
      v12[0] = a2;
      v12[10] = a3;
      v13 = v5;
      if ( v8 - v6 <= 335 )
      {
        luaD_growstack(result, 20);
        v6 = *(_QWORD *)(v4 + 16);
      }
      *(_QWORD *)(v5 + 8) = v6 + 320;
      *(_BYTE *)(v4 + 201) = 0;
      *(_BYTE *)(v5 + 66) |= 4u;
      result = v3(v4, v12);
      *(_BYTE *)(v4 + 201) = 1;
      v11 = *(_QWORD *)(v4 + 56);
      *(_QWORD *)(v5 + 8) = v11 + v10;
      *(_QWORD *)(v4 + 16) = v11 + v9;
      *(_BYTE *)(v5 + 66) &= ~4u;
    }
  }
  return result;
}
