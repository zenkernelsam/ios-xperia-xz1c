// _tcp_netif_ip_addr_changed @ 0x100443d58
__int64 __fastcall tcp_netif_ip_addr_changed(__int64 result, int *a2)
{
  __int64 v3; // x20
  int v4; // w8
  int v5; // w8
  __int64 i; // x8
  int v7; // w9
  int v8; // w10
  int v9; // w11
  int v10; // w9

  if ( !result )
    return result;
  v3 = result;
  v4 = *(_DWORD *)result;
  if ( *(_BYTE *)(result + 20) == 6 )
  {
    if ( v4 || *(_DWORD *)(result + 4) || *(_DWORD *)(result + 8) )
      goto LABEL_8;
    v4 = *(_DWORD *)(result + 12);
  }
  if ( !v4 )
    return result;
LABEL_8:
  sub_100443EC4(result, tcp_active_pcbs);
  result = sub_100443EC4(v3, tcp_bound_pcbs);
  if ( !a2 )
    return result;
  v5 = *a2;
  if ( *((_BYTE *)a2 + 20) != 6 )
  {
LABEL_14:
    if ( !v5 )
      return result;
    goto LABEL_15;
  }
  if ( !v5 && !a2[1] && !a2[2] )
  {
    v5 = a2[3];
    goto LABEL_14;
  }
LABEL_15:
  for ( i = tcp_listen_pcbs; i; i = *(_QWORD *)(i + 56) )
  {
    v7 = *(unsigned __int8 *)(i + 20);
    if ( v7 == *(unsigned __int8 *)(v3 + 20) )
    {
      v8 = *(_DWORD *)i;
      v9 = *(_DWORD *)v3;
      if ( v7 == 6 )
      {
        if ( v8 != v9
          || *(_DWORD *)(i + 4) != *(_DWORD *)(v3 + 4)
          || *(_DWORD *)(i + 8) != *(_DWORD *)(v3 + 8)
          || *(_DWORD *)(i + 12) != *(_DWORD *)(v3 + 12)
          || *(unsigned __int8 *)(i + 16) != *(unsigned __int8 *)(v3 + 16) )
        {
          continue;
        }
LABEL_25:
        v10 = *((unsigned __int8 *)a2 + 20);
        *(_BYTE *)(i + 20) = v10;
        *(_DWORD *)i = *a2;
        if ( v10 == 6 )
        {
          *(_DWORD *)(i + 4) = a2[1];
          *(_DWORD *)(i + 8) = a2[2];
          *(_DWORD *)(i + 12) = a2[3];
          *(_BYTE *)(i + 16) = *((_BYTE *)a2 + 16);
        }
        else
        {
          *(_QWORD *)(i + 9) = 0;
          *(_QWORD *)(i + 4) = 0;
        }
        continue;
      }
      if ( v8 == v9 )
        goto LABEL_25;
    }
  }
  return result;
}
