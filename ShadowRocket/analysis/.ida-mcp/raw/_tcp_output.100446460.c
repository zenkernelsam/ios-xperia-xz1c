// _tcp_output @ 0x100446460
__int64 __fastcall tcp_output(int *a1)
{
  unsigned int v2; // w22
  __int64 v3; // x21
  __int64 v4; // x0
  __int64 v5; // x20
  int v6; // w8
  __int16 v7; // w8
  int v9; // w0
  _QWORD *v10; // x8
  __int64 *v11; // x23
  _QWORD *v12; // x24
  int *v13; // x0
  __int64 v14; // x28
  __int16 v15; // w8
  int v16; // w8
  unsigned int v17; // w8
  unsigned int v18; // w9
  __int64 v19; // x8
  unsigned int v20; // w10
  __int64 v21; // x0
  int v22; // w9
  __int64 v23; // x10
  unsigned int v24; // w8
  int v25; // w9
  int v26; // w10
  int v27; // w11
  __int64 v28; // x9
  __int64 *v29; // x10
  __int64 *v30; // x9
  __int16 v31; // w8
  int v32; // w8

  if ( (int *)tcp_input_pcb == a1 )
  {
    LOBYTE(v9) = 0;
    return (unsigned int)(char)v9;
  }
  if ( *((unsigned __int16 *)a1 + 76) >= (unsigned int)*((unsigned __int16 *)a1 + 64) )
    v2 = *((unsigned __int16 *)a1 + 64);
  else
    v2 = *((unsigned __int16 *)a1 + 76);
  v3 = *((_QWORD *)a1 + 21);
  if ( !v3 )
    goto LABEL_18;
  v4 = sub_100446924(a1, a1, a1 + 6);
  if ( !v4 )
  {
LABEL_26:
    LOBYTE(v9) = -4;
    return (unsigned int)(char)v9;
  }
  v5 = v4;
  v6 = *a1;
  if ( *((_BYTE *)a1 + 20) == 6 )
  {
    if ( v6 || a1[1] || a1[2] )
      goto LABEL_13;
    v6 = a1[3];
  }
  if ( !v6 )
  {
    if ( *((_BYTE *)a1 + 44) == 6 )
    {
      v13 = ip6_select_source_address(v4, (unsigned int *)a1 + 6);
      if ( !v13 )
        goto LABEL_26;
    }
    else
    {
      v13 = (int *)(v4 + 8);
    }
    v32 = *((unsigned __int8 *)v13 + 20);
    *((_BYTE *)a1 + 20) = v32;
    *a1 = *v13;
    if ( v32 == 6 )
    {
      a1[1] = v13[1];
      a1[2] = v13[2];
      a1[3] = v13[3];
      *((_BYTE *)a1 + 16) = *((_BYTE *)v13 + 16);
    }
    else
    {
      *(_QWORD *)((char *)a1 + 9) = 0;
      *(_QWORD *)(a1 + 1) = 0;
    }
  }
LABEL_13:
  if ( bswap32(*(_DWORD *)(*(_QWORD *)(v3 + 24) + 4LL)) - a1[31] + *(unsigned __int16 *)(v3 + 16) > v2 )
  {
    if ( v2 == *((unsigned __int16 *)a1 + 76) && !*((_QWORD *)a1 + 22) && !*((_BYTE *)a1 + 253) )
    {
      *((_WORD *)a1 + 126) = 256;
      *((_BYTE *)a1 + 254) = 0;
    }
LABEL_18:
    v7 = *((_WORD *)a1 + 41);
    if ( (v7 & 2) == 0 )
    {
LABEL_71:
      LOBYTE(v9) = 0;
      v31 = v7 & 0xFF7F;
      goto LABEL_72;
    }
    return tcp_send_empty_ack(a1);
  }
  v11 = (__int64 *)(a1 + 44);
  v10 = (_QWORD *)*((_QWORD *)a1 + 22);
  *((_BYTE *)a1 + 253) = 0;
  if ( v10 )
  {
    do
    {
      v12 = v10;
      v10 = (_QWORD *)*v10;
    }
    while ( v10 );
  }
  else
  {
    v12 = 0;
  }
  while ( 1 )
  {
    v14 = *(_QWORD *)(v3 + 24);
    if ( bswap32(*(_DWORD *)(v14 + 4)) - a1[31] + *(unsigned __int16 *)(v3 + 16) > v2
      || *v11
      && (v15 = *((_WORD *)a1 + 41), (v15 & 0x44) == 0)
      && ((v28 = *((_QWORD *)a1 + 21)) == 0
       || !*(_QWORD *)v28 && *(unsigned __int16 *)(v28 + 16) < (unsigned int)*((unsigned __int16 *)a1 + 53))
      && *((_WORD *)a1 + 78)
      && (v15 & 0xA0) == 0
      && *((unsigned __int16 *)a1 + 79) < 0x42u )
    {
LABEL_70:
      v7 = *((_WORD *)a1 + 41);
      goto LABEL_71;
    }
    v16 = a1[18];
    if ( v16 != 2 )
      *(_WORD *)(v14 + 12) |= 0x1000u;
    if ( *(_BYTE *)(*(_QWORD *)(v3 + 8) + 22LL) == 1 )
      break;
LABEL_45:
    *((_QWORD *)a1 + 21) = *(_QWORD *)v3;
    if ( v16 != 2 )
      *((_WORD *)a1 + 41) &= 0xFFFCu;
    v23 = *(_QWORD *)(v3 + 24);
    v24 = bswap32(*(_DWORD *)(v23 + 4));
    v25 = *(unsigned __int16 *)(v3 + 16);
    v26 = *(_WORD *)(v23 + 12) & 0x300;
    v27 = v24 + v25;
    if ( v26 )
      ++v27;
    if ( a1[34] - v27 < 0 )
      a1[34] = v27;
    if ( v25 | (v26 != 0) )
    {
      *(_QWORD *)v3 = 0;
      if ( *v11 )
      {
        if ( (int)(v24 - bswap32(*(_DWORD *)(v12[3] + 4LL))) < 0 )
        {
          v29 = (__int64 *)(a1 + 44);
          do
          {
            v30 = v29;
            v29 = (__int64 *)*v29;
          }
          while ( v29 && (int)(bswap32(*(_DWORD *)(v29[3] + 4)) - v24) < 0 );
          *(_QWORD *)v3 = v29;
          *v30 = v3;
          goto LABEL_69;
        }
        *v12 = v3;
      }
      else
      {
        *v11 = v3;
      }
      v12 = (_QWORD *)v3;
    }
    else
    {
      tcp_seg_free(v3);
    }
LABEL_69:
    v3 = *((_QWORD *)a1 + 21);
    if ( !v3 )
      goto LABEL_70;
  }
  v17 = a1[23];
  *(_DWORD *)(v14 + 8) = bswap32(v17);
  v18 = *((unsigned __int16 *)a1 + 49);
  *(_WORD *)(v14 + 14) = __rev16(v18);
  a1[25] = v17 + v18;
  if ( (*(_BYTE *)(v3 + 18) & 1) != 0 )
    *(_DWORD *)(v14 + 20) = bswap32(tcp_eff_send_mss_netif(4004, v5, (__int64)(a1 + 6)) | 0x2040000);
  if ( (__int16)a1[26] < 0 )
    *((_WORD *)a1 + 52) = 0;
  v19 = *(_QWORD *)(v3 + 24);
  if ( !a1[27] )
  {
    v20 = bswap32(*(_DWORD *)(v19 + 4));
    a1[27] = tcp_ticks;
    a1[28] = v20;
  }
  v21 = *(_QWORD *)(v3 + 8);
  v22 = v19 - *(_DWORD *)(v21 + 8);
  *(_WORD *)(v21 + 18) -= v22;
  LOWORD(v22) = *(_WORD *)(v21 + 16) - v22;
  *(_WORD *)(v21 + 16) = v22;
  *(_QWORD *)(v21 + 8) = v19;
  *(_WORD *)(v19 + 16) = 0;
  *(_WORD *)(*(_QWORD *)(v3 + 24) + 16LL) = ip_chksum_pseudo(
                                              v21,
                                              6,
                                              (unsigned __int16)v22,
                                              (int8x16_t *)a1,
                                              (int8x16_t *)(a1 + 6));
  if ( *((_BYTE *)a1 + 44) == 6 )
    v9 = ip6_output_if(
           *(_QWORD *)(v3 + 8),
           a1,
           (unsigned int *)a1 + 6,
           *((unsigned __int8 *)a1 + 51),
           *((unsigned __int8 *)a1 + 50),
           6,
           v5);
  else
    v9 = ip4_output_if();
  if ( !v9 )
  {
    v16 = a1[18];
    goto LABEL_45;
  }
  v31 = *((_WORD *)a1 + 41) | 0x80;
LABEL_72:
  *((_WORD *)a1 + 41) = v31;
  return (unsigned int)(char)v9;
}
