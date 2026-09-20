// _luaK_patchclose @ 0x1004233cc
__int64 __fastcall luaK_patchclose(__int64 result, int a2, __int16 a3)
{
  __int64 v3; // x8
  unsigned int v4; // w11

  if ( a2 != -1 )
  {
    v3 = *(_QWORD *)(*(_QWORD *)result + 56LL);
    do
    {
      v4 = *(_DWORD *)(v3 + 4LL * a2);
      *(_DWORD *)(v3 + 4LL * a2) = v4 & 0xFFFFC03F | ((a3 << 6) + 64) & 0x3FC0;
      a2 += (v4 >> 14) - 0x1FFFF + 1;
    }
    while ( v4 >> 14 != 131070 && a2 != -1 );
  }
  return result;
}
