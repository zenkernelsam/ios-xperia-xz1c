// _HIST_add @ 0x1004d1840
__int64 __fastcall HIST_add(__int64 result, unsigned __int8 *a2, __int64 a3)
{
  unsigned __int8 *v3; // x8
  unsigned int v4; // t1

  if ( a3 >= 1 )
  {
    v3 = &a2[a3];
    do
    {
      v4 = *a2++;
      ++*(_DWORD *)(result + 4LL * v4);
    }
    while ( a2 < v3 );
  }
  return result;
}
