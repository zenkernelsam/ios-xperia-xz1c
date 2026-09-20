// _decNumberReduce @ 0x1003be554
__int64 __fastcall decNumberReduce(__int64 a1, __int64 a2, __int64 a3)
{
  _BYTE v6[4]; // [xsp+4h] [xbp-1Ch] BYREF
  __int64 v7; // [xsp+8h] [xbp-18h] BYREF

  v7 = 0;
  if ( (*(_BYTE *)(a2 + 8) & 0x30) != 0 )
  {
    sub_1003BDFCC(a1);
  }
  else
  {
    *(_BYTE *)(a1 + 8) = *(_BYTE *)(a2 + 8);
    *(_DWORD *)(a1 + 4) = *(_DWORD *)(a2 + 4);
    sub_1003BCF7C(a1, a3);
    sub_1003BD238(a1, a3, &v7, (char *)&v7 + 4);
    sub_1003BE60C(a1, a3, 1, 0, v6);
  }
  if ( HIDWORD(v7) )
    sub_1003BD3A0(a1, HIDWORD(v7), a3);
  return a1;
}
