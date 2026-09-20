// _luaK_concat @ 0x100423278
__int64 __fastcall luaK_concat(__int64 result, int *a2, int a3)
{
  int v3; // w8
  int v4; // w11

  if ( a3 != -1 )
  {
    v3 = *a2;
    if ( *a2 == -1 )
    {
      *a2 = a3;
    }
    else
    {
      do
      {
        v4 = (*(_DWORD *)(*(_QWORD *)(*(_QWORD *)result + 56LL) + 4LL * v3) >> 14) - 0x1FFFF;
        v3 += v4 + 1;
      }
      while ( v4 != -1 && v3 != -1 );
      return sub_100423418();
    }
  }
  return result;
}
