// _tcp_connect @ 0x100443418
__int64 __fastcall tcp_connect(__int64 a1, __int64 a2, __int16 a3, __int64 a4)
{
  __int64 v4; // x19
  int v7; // w8
  _BYTE *v8; // x24
  int v9; // w0
  __int64 v10; // x0
  __int64 v11; // x22
  int v12; // w8
  int v13; // w23
  int v14; // w0
  int v15; // w8
  __int64 v16; // x1
  __int64 *v17; // x9
  __int64 v18; // x8
  __int64 v19; // x9
  _DWORD *v20; // x0
  int v22; // w8

  v4 = a1;
  LOBYTE(a1) = -16;
  if ( !v4 || !a2 )
    return (unsigned int)(char)a1;
  if ( *(_DWORD *)(v4 + 72) )
  {
    LOBYTE(a1) = -10;
    return (unsigned int)(char)a1;
  }
  if ( (*(_BYTE *)(v4 + 77) & 1) != 0 )
  {
    LOBYTE(a1) = -6;
    return (unsigned int)(char)a1;
  }
  v7 = *(unsigned __int8 *)(a2 + 20);
  *(_BYTE *)(v4 + 44) = v7;
  *(_DWORD *)(v4 + 24) = *(_DWORD *)a2;
  if ( v7 == 6 )
  {
    *(_DWORD *)(v4 + 28) = *(_DWORD *)(a2 + 4);
    *(_DWORD *)(v4 + 32) = *(_DWORD *)(a2 + 8);
    *(_DWORD *)(v4 + 36) = *(_DWORD *)(a2 + 12);
    *(_BYTE *)(v4 + 40) = *(_BYTE *)(a2 + 16);
    v8 = (_BYTE *)(v4 + 40);
    *(_WORD *)(v4 + 80) = a3;
    v9 = *(unsigned __int8 *)(v4 + 48);
    if ( !*(_BYTE *)(v4 + 48) )
    {
      v10 = ip6_route(v4, v4 + 24);
      goto LABEL_13;
    }
    goto LABEL_11;
  }
  v8 = (_BYTE *)(v4 + 40);
  *(_QWORD *)(v4 + 33) = 0;
  *(_QWORD *)(v4 + 28) = 0;
  *(_WORD *)(v4 + 80) = a3;
  v9 = *(unsigned __int8 *)(v4 + 48);
  if ( *(_BYTE *)(v4 + 48) )
  {
LABEL_11:
    v10 = (__int64)netif_get_by_index(v9);
    goto LABEL_13;
  }
  v10 = ip4_route((_DWORD *)(v4 + 24));
LABEL_13:
  v11 = v10;
  if ( !v10 )
  {
LABEL_36:
    LOBYTE(a1) = -4;
    return (unsigned int)(char)a1;
  }
  v12 = *(_DWORD *)v4;
  if ( *(_BYTE *)(v4 + 20) == 6 )
  {
    if ( v12 || *(_DWORD *)(v4 + 4) || *(_DWORD *)(v4 + 8) )
      goto LABEL_20;
    v12 = *(_DWORD *)(v4 + 12);
  }
  if ( v12 )
    goto LABEL_20;
  if ( *(_BYTE *)(a2 + 20) == 6 )
  {
    v20 = ip6_select_source_address(v10, (unsigned int *)a2);
    if ( !v20 )
      goto LABEL_36;
  }
  else
  {
    v20 = (_DWORD *)(v10 + 8);
  }
  v22 = *((unsigned __int8 *)v20 + 20);
  *(_BYTE *)(v4 + 20) = v22;
  *(_DWORD *)v4 = *v20;
  if ( v22 == 6 )
  {
    *(_DWORD *)(v4 + 4) = v20[1];
    *(_DWORD *)(v4 + 8) = v20[2];
    *(_DWORD *)(v4 + 12) = v20[3];
    *(_BYTE *)(v4 + 16) = *((_BYTE *)v20 + 16);
  }
  else
  {
    *(_QWORD *)(v4 + 9) = 0;
    *(_QWORD *)(v4 + 4) = 0;
  }
LABEL_20:
  if ( *(_BYTE *)(v4 + 44) == 6 && !*v8 && (*(_DWORD *)(v4 + 24) & 0xC0FF) == 0x80FE )
    *v8 = *(_BYTE *)(v11 + 214) + 1;
  v13 = *(unsigned __int16 *)(v4 + 78);
  if ( *(_WORD *)(v4 + 78) || (v14 = sub_100443010(), *(_WORD *)(v4 + 78) = v14, v14) )
  {
    dword_1007FF2BC += tcp_ticks;
    v15 = dword_1007FF2BC;
    *(_DWORD *)(v4 + 92) = 0;
    *(_DWORD *)(v4 + 136) = v15--;
    *(_DWORD *)(v4 + 124) = v15;
    *(_DWORD *)(v4 + 144) = v15;
    *(_DWORD *)(v4 + 148) = v15;
    *(_QWORD *)(v4 + 96) = 0xFFFFFFFFLL;
    *(_WORD *)(v4 + 152) = -1;
    *(_WORD *)(v4 + 106) = 536;
    *(_WORD *)(v4 + 106) = tcp_eff_send_mss_netif(536, v11, v4 + 24);
    *(_WORD *)(v4 + 128) = 1;
    *(_QWORD *)(v4 + 224) = a4;
    a1 = tcp_enqueue_flags(v4, 2);
    if ( !(_DWORD)a1 )
    {
      *(_DWORD *)(v4 + 72) = 2;
      if ( v13 )
      {
        v17 = &tcp_bound_pcbs;
        v18 = tcp_bound_pcbs;
        if ( tcp_bound_pcbs == v4 )
        {
LABEL_32:
          *v17 = *(_QWORD *)(v18 + 56);
        }
        else
        {
          while ( v18 )
          {
            v19 = v18;
            v18 = *(_QWORD *)(v18 + 56);
            if ( v18 == v4 )
            {
              v17 = (__int64 *)(v19 + 56);
              v18 = v4;
              goto LABEL_32;
            }
          }
        }
      }
      *(_QWORD *)(v4 + 56) = tcp_active_pcbs;
      tcp_active_pcbs = v4;
      tcp_timer_needed(a1, v16);
      tcp_active_pcbs_changed = 1;
      tcp_output(v4);
      LOBYTE(a1) = 0;
    }
  }
  else
  {
    LOBYTE(a1) = -2;
  }
  return (unsigned int)(char)a1;
}
