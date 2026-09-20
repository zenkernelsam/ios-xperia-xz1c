// _HIST_count_simple @ 0x1004d1868
__int64 __fastcall HIST_count_simple(unsigned int *a1, unsigned int *a2, unsigned __int8 *a3, __int64 a4)
{
  unsigned int *v7; // x19
  unsigned int v8; // w23
  unsigned __int8 *v9; // x8
  int v10; // t1
  unsigned int v11; // w8
  __int64 result; // x0
  unsigned __int64 v14; // x9
  unsigned int v15; // w10
  unsigned int v16; // t1

  v7 = a1;
  v8 = *a2;
  bzero(a1, 4LL * (*a2 + 1));
  if ( a4 )
  {
    if ( a4 >= 1 )
    {
      v9 = &a3[a4];
      do
      {
        v10 = *a3++;
        ++v7[v10];
      }
      while ( a3 < v9 );
    }
    do
      v11 = v8;
    while ( !v7[v8--] );
    LODWORD(result) = 0;
    *a2 = v8 + 1;
    v14 = -1;
    do
    {
      v16 = *v7++;
      v15 = v16;
      if ( v16 <= (unsigned int)result )
        result = (unsigned int)result;
      else
        result = v15;
      ++v14;
    }
    while ( v14 < v11 );
  }
  else
  {
    *a2 = 0;
    return 0;
  }
  return result;
}
