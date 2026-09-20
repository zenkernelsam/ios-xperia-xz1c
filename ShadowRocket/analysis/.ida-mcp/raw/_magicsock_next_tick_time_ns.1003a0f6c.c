// _magicsock_next_tick_time_ns @ 0x1003a0f6c
unsigned __int64 __fastcall magicsock_next_tick_time_ns(__int64 a1)
{
  unsigned __int16 *v1; // x8
  __int64 v2; // x9
  __int64 v3; // x10
  unsigned __int64 result; // x0
  unsigned int v5; // t1
  __int64 v6; // x17
  int v7; // w1
  unsigned __int64 v8; // x17
  unsigned __int64 v9; // x1
  __int64 v10; // x2
  unsigned __int64 v11; // x2
  __int64 v12; // x2
  __int64 v13; // x3
  unsigned __int64 v14; // x17
  unsigned __int64 v15; // x1
  unsigned __int64 v16; // x17
  unsigned __int64 v17; // x1

  if ( a1 )
  {
    v1 = (unsigned __int16 *)(a1 + 519440);
    v2 = *(unsigned int *)(a1 + 520464);
    if ( (int)v2 >= 1 )
    {
      v3 = a1 + 265488;
      result = -1;
      while ( 1 )
      {
        v5 = *v1++;
        v6 = v3 + 496LL * v5;
        if ( *(_BYTE *)v6 == 1 )
        {
          v7 = *(_DWORD *)(v6 + 4);
          if ( v7 != 5 )
          {
            if ( v7 == 4 )
            {
              v8 = *(_QWORD *)(v6 + 488);
              if ( v8 >= result )
                v9 = result;
              else
                v9 = v8;
              if ( v8 )
                result = v9;
            }
            else
            {
              if ( *(_BYTE *)(v6 + 138) == 1 )
              {
                v10 = *(_QWORD *)(v6 + 480);
                v11 = v10 ? v10 + 1000000000 : 0LL;
                if ( v11 < result )
                  result = v11;
              }
              v12 = *(_QWORD *)(v6 + 464);
              v13 = *(_QWORD *)(v6 + 472);
              if ( v7 == 1 )
              {
                v14 = v13 + 3000000000LL;
                if ( !v13 )
                  v14 = 0;
                if ( v14 >= result )
                  v14 = result;
                result = v12 + 10000000000LL;
                if ( v12 + 10000000000LL >= v14 )
                  result = v14;
                if ( !result )
                  return result;
              }
              else
              {
                v15 = v13 + 2000000000;
                if ( !v13 )
                  v15 = 0;
                if ( v15 < result )
                  result = v15;
                if ( v12 + 30000000000LL < result )
                  result = v12 + 30000000000LL;
                v16 = *(_QWORD *)(v6 + 488);
                if ( v16 >= result )
                  v17 = result;
                else
                  v17 = v16;
                if ( v16 )
                  result = v17;
                if ( !result )
                  return result;
              }
            }
          }
        }
        if ( !--v2 )
          return result;
      }
    }
  }
  return -1;
}
