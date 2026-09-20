// _nd6_cleanup_netif @ 0x100441680
__int64 __fastcall nd6_cleanup_netif(__int64 result)
{
  __int64 v1; // x19
  __int64 i; // x8
  __int64 j; // x20
  char *v4; // x8
  __int64 v5; // x9
  _QWORD *v6; // x10
  __int64 k; // x8
  char *v8; // x10

  v1 = result;
  for ( i = 24; i != 224; i += 40 )
  {
    if ( *(_QWORD *)((char *)&prefix_list + i) == result )
      *(_QWORD *)((char *)&prefix_list + i) = 0;
  }
  for ( j = 0; j != 10; ++j )
  {
    v4 = (char *)&neighbor_cache + 56 * j;
    if ( *((_QWORD *)v4 + 3) == v1 )
    {
      v5 = 3;
      v6 = default_router_list;
      do
      {
        if ( (char *)*v6 == v4 )
        {
          *v6 = 0;
          *((_BYTE *)v6 + 12) = 0;
        }
        v6 += 2;
        --v5;
      }
      while ( v5 );
      v4[49] = 0;
      result = sub_100441154((unsigned int)(char)j);
    }
  }
  for ( k = 0; k != 480; k += 48 )
  {
    v8 = (char *)&destination_cache + k;
    *(_QWORD *)v8 = 0;
    *((_QWORD *)v8 + 1) = 0;
    v8[16] = 0;
  }
  return result;
}
