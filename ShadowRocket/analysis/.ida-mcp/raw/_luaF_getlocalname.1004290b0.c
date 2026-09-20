// _luaF_getlocalname @ 0x1004290b0
__int64 __fastcall luaF_getlocalname(__int64 a1, int a2, int a3)
{
  __int64 v3; // x8
  _DWORD *i; // x9

  v3 = *(unsigned int *)(a1 + 36);
  if ( (int)v3 >= 1 )
  {
    for ( i = (_DWORD *)(*(_QWORD *)(a1 + 80) + 12LL); *(i - 1) <= a3; i += 4 )
    {
      if ( *i > a3 && !--a2 )
        return *(_QWORD *)(i - 3) + 24LL;
      if ( !--v3 )
        return 0;
    }
  }
  return 0;
}
