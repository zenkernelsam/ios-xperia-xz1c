// _decNumberAbs @ 0x1003bd3d8
__int64 __fastcall decNumberAbs(__int64 a1, __int64 a2, __int64 a3)
{
  int v5; // w9
  unsigned int v7; // [xsp+0h] [xbp-20h] BYREF
  _DWORD v8[2]; // [xsp+4h] [xbp-1Ch] BYREF
  char v9; // [xsp+Ch] [xbp-14h]
  __int16 v10; // [xsp+Eh] [xbp-12h]

  v9 = 0;
  v10 = 0;
  v5 = *(_DWORD *)(a2 + 4);
  v7 = 0;
  v8[0] = 1;
  v8[1] = v5;
  sub_1003BD44C(a1, v8, a2, a3, *(_BYTE *)(a2 + 8) & 0x80, &v7);
  if ( v7 )
    sub_1003BD3A0(a1, v7, a3);
  return a1;
}
