// _decNumberCompare @ 0x1003bdb68
__int64 __fastcall decNumberCompare(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  unsigned int v7; // [xsp+Ch] [xbp-14h] BYREF

  v7 = 0;
  sub_1003BDBB8(a1, a2, a3, a4, 1, &v7);
  if ( v7 )
    sub_1003BD3A0(a1, v7, a4);
  return a1;
}
