// _tcp_listen_on_netif @ 0x100443098
__int64 __fastcall tcp_listen_on_netif(__int64 a1, __int64 a2)
{
  char v2; // w8
  __int64 v4; // x12
  char i; // w13
  char v6; // w11
  __int64 v7; // x12
  int v8; // w13
  int v9; // w14
  char v11; // w8
  int v12; // w9

  v2 = -16;
  if ( a1 && a2 )
  {
    if ( *(_DWORD *)(a1 + 72) || *(_WORD *)(a1 + 78) || (*(_BYTE *)(a1 + 77) & 3) != 0 || *(_BYTE *)(a1 + 48) )
    {
      return (unsigned int)-6;
    }
    else
    {
      v4 = 0;
      for ( i = 1; ; i = 0 )
      {
        v6 = i;
        v7 = *tcp_pcb_lists[v4];
        if ( v7 )
          break;
LABEL_19:
        v4 = 1;
        if ( (v6 & 1) == 0 )
        {
          v11 = *(_BYTE *)(a1 + 77) | 1;
          v12 = *(unsigned __int8 *)(a1 + 20);
          if ( v12 != 46 )
          {
            if ( v12 == 6 )
            {
              *(_QWORD *)a1 = 0;
              *(_QWORD *)(a1 + 8) = 0;
              *(_BYTE *)(a1 + 16) = 0;
              *(_BYTE *)(a1 + 20) = 6;
            }
            else
            {
              *(_BYTE *)(a1 + 20) = 0;
              *(_QWORD *)a1 = 0;
              *(_QWORD *)(a1 + 8) = 0;
              *(_BYTE *)(a1 + 16) = 0;
            }
          }
          *(_BYTE *)(a1 + 77) = v11;
          *(_WORD *)(a1 + 78) = 0;
          *(_BYTE *)(a1 + 48) = *(_BYTE *)(a2 + 214) + 1;
          *(_QWORD *)(a1 + 56) = tcp_bound_pcbs;
          tcp_bound_pcbs = a1;
          tcp_timer_needed(a1, a2);
          return 0;
        }
      }
      while ( 1 )
      {
        if ( (*(_BYTE *)(v7 + 77) & 1) != 0
          && *(unsigned __int8 *)(v7 + 48) == (unsigned __int8)(*(_BYTE *)(a2 + 214) + 1) )
        {
          v8 = *(unsigned __int8 *)(a1 + 20);
          if ( v8 == 46 )
            break;
          v9 = *(unsigned __int8 *)(v7 + 20);
          if ( v9 == 46 || v8 == v9 )
            break;
        }
        v7 = *(_QWORD *)(v7 + 56);
        if ( !v7 )
          goto LABEL_19;
      }
      return (unsigned int)-8;
    }
  }
  return (unsigned int)v2;
}
