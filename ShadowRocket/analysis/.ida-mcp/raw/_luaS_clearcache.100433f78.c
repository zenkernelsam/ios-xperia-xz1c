// _luaS_clearcache @ 0x100433f78
__int64 __fastcall luaS_clearcache(__int64 result)
{
  __int64 v1; // x8
  __int64 v2; // x9

  v1 = 0;
  v2 = result + 512;
  do
  {
    if ( (*(_BYTE *)(*(_QWORD *)(v2 + v1) + 9LL) & 3) != 0 )
      *(_QWORD *)(v2 + v1) = *(_QWORD *)(result + 240);
    v1 += 8;
  }
  while ( v1 != 1016 );
  return result;
}
