// _ikcp_check @ 0x1003f7d84
__int64 __fastcall ikcp_check(_DWORD *a1, __int64 a2)
{
  int v2; // w8
  int v3; // w8
  int v4; // w9
  _DWORD *v5; // x11
  int v6; // w12

  if ( a1[28] )
  {
    v2 = a1[21];
    if ( (unsigned int)(a2 - v2 - 10000) < 0xFFFFB1E0 )
      v2 = a2;
    if ( (int)a2 - v2 < 0 )
    {
      v3 = v2 - a2;
      v4 = 0x7FFFFFFF;
      v5 = a1 + 42;
      while ( 1 )
      {
        v5 = *(_DWORD **)v5;
        if ( v5 == a1 + 42 )
          break;
        v6 = v5[12] - a2;
        if ( v6 < v4 )
          v4 = v5[12] - a2;
        if ( v6 <= 0 )
          return a2;
      }
      if ( v4 < v3 )
        v3 = v4;
      if ( (unsigned int)v3 >= a1[20] )
        v3 = a1[20];
      return (unsigned int)(v3 + a2);
    }
  }
  return a2;
}
