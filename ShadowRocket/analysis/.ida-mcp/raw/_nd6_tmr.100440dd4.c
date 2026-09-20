// _nd6_tmr @ 0x100440dd4
void nd6_tmr()
{
  __int64 v0; // x20
  char v1; // w21
  char *v2; // x19
  unsigned int v3; // w8
  char *v4; // x8
  unsigned int v5; // w9
  __int64 v6; // x0
  char *v7; // x1
  __int64 v8; // x2
  char *v9; // x25
  unsigned int v10; // w8
  bool v11; // cf
  unsigned int v12; // w8
  char *v13; // x8
  int v14; // w9
  int v15; // w9
  char *v16; // x8
  unsigned int v17; // w9
  __int64 i; // x8
  __int64 j; // x8
  char *v20; // x11
  __int64 v21; // x12
  int v22; // w13
  int v23; // w13
  __int64 v24; // x13
  unsigned __int8 *v25; // x14
  unsigned __int8 *v26; // x15
  _DWORD *v27; // x8
  __int64 v28; // x9
  __int64 k; // x19
  __int64 v30; // x23
  __int64 v31; // x20
  int v32; // w8
  __int64 m; // x19

  v0 = 0;
  v1 = 0;
  do
  {
    v2 = (char *)&neighbor_cache + v0;
    v3 = *((unsigned __int8 *)&neighbor_cache + v0 + 48);
    if ( v3 > 2 )
    {
      switch ( v3 )
      {
        case 3u:
          v13 = (char *)&neighbor_cache + v0;
          v14 = *(_DWORD *)((char *)&neighbor_cache + v0 + 52) + 1;
          break;
        case 4u:
          v13 = (char *)&neighbor_cache + v0;
          v15 = *(_DWORD *)((char *)&neighbor_cache + v0 + 52);
          v11 = v15 != 0;
          v14 = v15 - 1;
          if ( v14 == 0 || !v11 )
          {
            v2[48] = 5;
            *((_DWORD *)v13 + 13) = 0;
            goto LABEL_25;
          }
          break;
        case 5u:
          v4 = (char *)&neighbor_cache + v0;
          v5 = *(_DWORD *)((char *)&neighbor_cache + v0 + 52);
          if ( v5 < 3 || v4[49] )
          {
            *((_DWORD *)v4 + 13) = v5 + 1;
            v6 = *((_QWORD *)v4 + 3);
            v7 = (char *)&neighbor_cache + v0;
            v8 = 0;
LABEL_22:
            sub_1004411B0(v6, v7, v8);
            goto LABEL_25;
          }
LABEL_24:
          sub_100441154((unsigned int)v1);
          goto LABEL_25;
        default:
          goto LABEL_25;
      }
      *((_DWORD *)v13 + 13) = v14;
      goto LABEL_25;
    }
    if ( v3 == 1 )
    {
      v16 = (char *)&neighbor_cache + v0;
      v17 = *(_DWORD *)((char *)&neighbor_cache + v0 + 52);
      if ( v17 < 3 || v16[49] )
      {
        *((_DWORD *)v16 + 13) = v17 + 1;
        v6 = *((_QWORD *)v16 + 3);
        v7 = (char *)&neighbor_cache + v0;
        v8 = 1;
        goto LABEL_22;
      }
      goto LABEL_24;
    }
    if ( v3 == 2 )
    {
      v9 = (char *)&neighbor_cache + v0;
      if ( *(_QWORD *)((char *)&neighbor_cache + v0 + 40) )
        sub_100440654((unsigned int)v1);
      v10 = *((_DWORD *)v9 + 13);
      v11 = v10 >= 0x3E8;
      v12 = v10 - 1000;
      if ( v12 != 0 && v11 )
      {
        *((_DWORD *)v9 + 13) = v12;
      }
      else
      {
        v2[48] = 3;
        *((_DWORD *)v9 + 13) = 0;
      }
    }
LABEL_25:
    ++v1;
    v0 += 56;
  }
  while ( v0 != 560 );
  for ( i = 0; i != 480; i += 48 )
    ++*(_DWORD *)((char *)&destination_cache + i + 44);
  for ( j = 0; j != 3; ++j )
  {
    v20 = (char *)&default_router_list + 16 * j;
    v21 = *(_QWORD *)v20;
    if ( *(_QWORD *)v20 )
    {
      v22 = *((_DWORD *)v20 + 2);
      v11 = v22 != 0;
      v23 = v22 - 1;
      if ( v23 != 0 && v11 )
      {
        *((_DWORD *)v20 + 2) = v23;
      }
      else
      {
        v24 = 10;
        v25 = (unsigned __int8 *)&unk_100B1DBF4;
        do
        {
          if ( *((_DWORD *)v25 - 4) == *(_DWORD *)v21
            && *((_DWORD *)v25 - 3) == *(_DWORD *)(v21 + 4)
            && *((_DWORD *)v25 - 2) == *(_DWORD *)(v21 + 8)
            && *((_DWORD *)v25 - 1) == *(_DWORD *)(v21 + 12)
            && *v25 == *(unsigned __int8 *)(v21 + 16) )
          {
            v26 = v25 - 36;
            *(_QWORD *)v26 = 0;
            *((_QWORD *)v26 + 1) = 0;
            v26[16] = 0;
          }
          v25 += 48;
          --v24;
        }
        while ( v24 );
        *(_BYTE *)(v21 + 49) = 0;
        *(_QWORD *)v20 = 0;
        *((_DWORD *)v20 + 2) = 0;
        v20[12] = 0;
      }
    }
  }
  v27 = &unk_100B1DB28;
  v28 = 5;
  do
  {
    if ( *((_QWORD *)v27 - 1) )
    {
      if ( *v27 > 1u )
      {
        --*v27;
      }
      else
      {
        *v27 = 0;
        *((_QWORD *)v27 - 1) = 0;
      }
    }
    v27 += 10;
    --v28;
  }
  while ( v28 );
  for ( k = netif_list; k; k = *(_QWORD *)k )
  {
    v30 = 0;
    v31 = k + 80;
    do
    {
      v32 = *(unsigned __int8 *)(k + v30 + 152);
      if ( (v32 & 8) != 0 )
      {
        if ( (v32 & 7) != 0 )
        {
          netif_ip6_addr_set_state(k, (unsigned int)(char)v30, 48);
        }
        else if ( (~*(unsigned __int8 *)(k + 211) & 5) == 0 )
        {
          netif_ip6_addr_set_state(k, (unsigned int)(char)v30, v32 | 1u);
          sub_1004411B0(k, v31, 5);
        }
      }
      ++v30;
      v31 += 24;
    }
    while ( v30 != 3 );
  }
  if ( byte_1008045B0 )
  {
    --byte_1008045B0;
  }
  else
  {
    byte_1008045B0 = 3;
    for ( m = netif_list; m; m = *(_QWORD *)m )
    {
      if ( *(_BYTE *)(m + 215)
        && (~*(unsigned __int8 *)(m + 211) & 5) == 0
        && (*(unsigned __int8 *)(m + 152) | 0x40) != 0x40
        && !(unsigned int)sub_100440A88(m) )
      {
        --*(_BYTE *)(m + 215);
      }
    }
  }
}
