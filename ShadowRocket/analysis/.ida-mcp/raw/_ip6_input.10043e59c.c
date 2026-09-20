// _ip6_input @ 0x10043e59c
__int64 __fastcall ip6_input(__int64 a1, __int64 a2)
{
  __int64 v3; // x24
  _WORD *v4; // x21
  unsigned int v5; // w8
  int v7; // w26
  int v8; // w8
  int v9; // w27
  int v10; // w12
  int v11; // w9
  int v12; // w10
  int v13; // w28
  int v14; // w13
  _BOOL4 v15; // w22
  _BOOL4 v17; // w14
  _BOOL4 v18; // w10
  char v19; // w10
  int v20; // w25
  char v21; // w9
  __int64 v22; // x9
  __int64 v23; // x9
  __int64 v24; // x10
  int v25; // w0
  _BOOL4 v26; // w8
  _BOOL4 v27; // w8
  int v28; // w25
  int v29; // w8
  unsigned __int8 *v30; // x24
  int v31; // t1
  unsigned __int8 *v32; // x22
  __int64 v33; // x1
  unsigned int v34; // w9
  unsigned int v36; // w8
  int v38; // w8
  unsigned __int8 *v39; // x2
  unsigned int v40; // w9
  unsigned int v41; // w9
  int v42; // w9
  unsigned int v43; // w8
  int v45; // w8
  unsigned int v46; // w9
  int v47; // w9
  __int64 v48; // x0
  int v49; // w8
  __int64 v50; // x0
  unsigned __int8 v51; // w1
  _BOOL4 v52; // w8
  _QWORD *v53; // x22
  int v54; // w0
  int v55; // w8
  _BOOL4 v56; // [xsp+4h] [xbp-5Ch]
  int v57; // [xsp+8h] [xbp-58h]
  int v58; // [xsp+Ch] [xbp-54h]

  v3 = *(_QWORD *)(a1 + 8);
  if ( (*(_DWORD *)v3 & 0xF0) != 0x60 )
    goto LABEL_6;
  if ( *(unsigned __int16 *)(a1 + 18) < 0x28u )
    goto LABEL_6;
  v4 = (_WORD *)(v3 + 4);
  v5 = bswap32(*(unsigned __int16 *)(v3 + 4));
  if ( *(unsigned __int16 *)(a1 + 16) - 40 < (int)HIWORD(v5) )
    goto LABEL_6;
  pbuf_realloc(a1, (unsigned __int16)(HIWORD(v5) + 40));
  v7 = *(_DWORD *)(v3 + 24);
  LODWORD(qword_100804E54) = v7;
  v8 = *(_DWORD *)(v3 + 28);
  HIDWORD(qword_100804E54) = v8;
  v9 = *(_DWORD *)(v3 + 32);
  dword_100804E5C = v9;
  v10 = *(_DWORD *)(v3 + 36);
  dword_100804E60 = v10;
  byte_100804E64 = 0;
  byte_100804E68 = 6;
  v11 = *(_DWORD *)(v3 + 8);
  LODWORD(xmmword_100804E3C) = v11;
  v12 = *(_DWORD *)(v3 + 12);
  DWORD1(xmmword_100804E3C) = v12;
  v13 = *(_DWORD *)(v3 + 16);
  DWORD2(xmmword_100804E3C) = v13;
  v14 = *(_DWORD *)(v3 + 20);
  HIDWORD(xmmword_100804E3C) = v14;
  byte_100804E4C = 0;
  byte_100804E50 = 6;
  v15 = (v7 | v8) == 0;
  if ( !(v7 | v8) && v9 == -65536 )
    goto LABEL_6;
  v17 = (v11 | v12) == 0;
  v18 = v13 == -65536 && (v11 | v12) == 0;
  if ( (_BYTE)v11 == 0xFF || v18 )
  {
LABEL_6:
    pbuf_free(a1);
    return 0;
  }
  if ( (v7 & 0xC0FF) == 0x80FE || (v7 & 0x8FFF) == 0x2FF || (v7 & 0x8FFF) == 0x1FF )
    v19 = *(_BYTE *)(a2 + 214) + 1;
  else
    v19 = 0;
  byte_100804E64 = v19;
  v20 = v11 & 0xC0FF;
  if ( v20 == 33022 )
    v21 = *(_BYTE *)(a2 + 214) + 1;
  else
    v21 = 0;
  byte_100804E4C = v21;
  qword_100804E30 = v3;
  ip_data = a2;
  qword_100804E20 = a2;
  if ( (_BYTE)v7 == 0xFF )
  {
    if ( v7 != 511 || v8 || v9 || (v22 = a2, v10 != 0x1000000) )
    {
      if ( v7 != 767 || v8 || v9 || (v22 = a2, v10 != 0x1000000) )
      {
        v22 = 0;
        if ( v7 == 767 && v9 == 0x1000000 && (unsigned __int8)v10 == 255 )
        {
          v23 = 152;
          v24 = 92;
          while ( (*(_BYTE *)(a2 + v23) & 0x10) == 0 || v8 || v10 != (*(_DWORD *)(a2 + v24) | 0xFF) )
          {
            v24 += 24;
            ++v23;
            if ( v24 == 164 )
              goto LABEL_46;
          }
          v22 = a2;
        }
      }
    }
  }
  else
  {
    v56 = v17;
    v57 = v14;
    v58 = v10;
    v25 = sub_10043EBD8(a2);
    v17 = v56;
    v14 = v57;
    LOBYTE(v10) = v58;
    v22 = a2;
    if ( !v25 )
    {
      v22 = 0;
      if ( (v7 & 0xC0FF) != 0x80FE && v20 != 33022 )
      {
        if ( v9 )
          v26 = 0;
        else
          v26 = v15;
        if ( v26 && v58 == 0x1000000 )
          goto LABEL_46;
        if ( v13 )
          v52 = 0;
        else
          v52 = v56;
        if ( v52 && v57 == 0x1000000 )
        {
LABEL_122:
          if ( (*(char *)(a2 + 211) & 0x80000000) == 0 )
            goto LABEL_124;
          v22 = a2;
          if ( *(_BYTE *)(v3 + 6) != 6 )
            goto LABEL_124;
          goto LABEL_56;
        }
        v53 = (_QWORD *)netif_list;
        if ( !netif_list )
        {
LABEL_46:
          v22 = 0;
        }
        else
        {
          while ( 1 )
          {
            if ( v53 != (_QWORD *)a2 )
            {
              v54 = sub_10043EBD8(v53);
              v17 = v56;
              v14 = v57;
              LOBYTE(v10) = v58;
              if ( v54 )
                break;
            }
            v22 = 0;
            v53 = (_QWORD *)*v53;
            if ( !v53 )
              goto LABEL_47;
          }
          v22 = (__int64)v53;
        }
      }
    }
  }
LABEL_47:
  if ( v13 )
    v27 = 0;
  else
    v27 = v17;
  if ( v27 && !v14 && (v7 != 767 || v9 != 0x1000000 || (unsigned __int8)v10 != 255) )
    goto LABEL_124;
  if ( !v22 )
    goto LABEL_122;
LABEL_56:
  ip_data = v22;
  v28 = 40;
  pbuf_remove_header(a1, 40);
  v31 = *(unsigned __int8 *)(v3 + 6);
  v30 = (unsigned __int8 *)(v3 + 6);
  v29 = v31;
  v32 = v30;
  while ( v29 <= 43 )
  {
    if ( !v29 )
    {
      v32 = *(unsigned __int8 **)(a1 + 8);
      v33 = 8LL * v32[1] + 8;
      v43 = *(unsigned __int16 *)(a1 + 18);
      if ( v43 >= 8 && (unsigned int)v33 <= v43 )
      {
        v28 += v33;
        v45 = 2;
        while ( 1 )
        {
          v39 = &v32[v45];
          v46 = *v39;
          if ( v46 > 4 )
          {
            if ( v46 != 5 && v46 != 194 )
              goto LABEL_98;
          }
          else
          {
            if ( !*v39 )
            {
              v47 = -1;
              goto LABEL_101;
            }
            if ( v46 != 1 )
            {
LABEL_98:
              v41 = v46 >> 6;
              if ( v41 )
                goto LABEL_110;
            }
          }
          v47 = v39[1];
LABEL_101:
          v45 += v47 + 2;
          if ( v45 >= (int)v33 )
            goto LABEL_102;
        }
      }
LABEL_124:
      pbuf_free(a1);
      goto LABEL_125;
    }
    if ( v29 != 43 )
      goto LABEL_132;
    v32 = *(unsigned __int8 **)(a1 + 8);
    v33 = 8LL * v32[1] + 8;
    v34 = *(unsigned __int16 *)(a1 + 18);
    if ( v34 < 8 || (unsigned int)v33 > v34 )
      goto LABEL_124;
    if ( v32[3] )
    {
      if ( (v32[1] & 1) != 0 )
      {
        LODWORD(v39) = (_DWORD)v32 + 1;
LABEL_140:
        v50 = a1;
        v51 = 0;
        goto LABEL_116;
      }
      if ( (v32[2] & 0xFE) != 2 )
      {
        LODWORD(v39) = (_DWORD)v32 + 2;
        goto LABEL_140;
      }
    }
    v28 += v33;
LABEL_102:
    v48 = a1;
LABEL_108:
    pbuf_remove_header(v48, v33);
    v29 = *v32;
    if ( !*v32 )
      goto LABEL_109;
  }
  if ( v29 == 44 )
  {
    if ( *(unsigned __int16 *)(a1 + 18) <= 7u )
      goto LABEL_124;
    v32 = *(unsigned __int8 **)(a1 + 8);
    v49 = *((unsigned __int16 *)v32 + 1);
    if ( (v49 & 0x100) != 0 && (*v4 & 0x700) != 0 )
    {
      v50 = a1;
      v51 = 0;
      LODWORD(v39) = (_DWORD)v4;
      goto LABEL_116;
    }
    if ( (v49 & 0xFFFFF9FF) != 0 )
      goto LABEL_124;
    v28 += 8;
    v48 = a1;
    v33 = 8;
    goto LABEL_108;
  }
  if ( v29 == 60 )
  {
    v32 = *(unsigned __int8 **)(a1 + 8);
    v33 = 8LL * v32[1] + 8;
    v36 = *(unsigned __int16 *)(a1 + 18);
    if ( v36 < 8 || (unsigned int)v33 > v36 )
      goto LABEL_124;
    v28 += v33;
    v38 = 2;
    while ( 1 )
    {
      v39 = &v32[v38];
      v40 = *v39;
      if ( v40 <= 4 )
      {
        if ( !*v39 )
        {
          v42 = -1;
          goto LABEL_84;
        }
        if ( v40 != 1 )
        {
LABEL_82:
          v41 = v40 >> 6;
          if ( v41 )
          {
LABEL_110:
            if ( v41 == 3 )
            {
              if ( (unsigned __int8)qword_100804E54 == 0xFF )
                goto LABEL_124;
            }
            else if ( v41 != 2 )
            {
              goto LABEL_124;
            }
            v50 = a1;
            v51 = 2;
LABEL_116:
            icmp6_param_problem(v50, v51, (int)v39);
            goto LABEL_124;
          }
        }
      }
      else if ( v40 != 5 && v40 != 194 && v40 != 201 )
      {
        goto LABEL_82;
      }
      v42 = v39[1];
LABEL_84:
      v38 += v42 + 2;
      if ( v38 >= (int)v33 )
        goto LABEL_102;
    }
  }
LABEL_132:
  word_100804E38 = v28;
  v55 = *v32;
  if ( v55 == 6 )
  {
    tcp_input(a1, a2);
  }
  else
  {
    if ( v55 != 58 )
    {
      if ( v55 != 59 )
      {
        pbuf_add_header_force(a1, (unsigned __int16)v28);
        if ( (unsigned __int8)qword_100804E54 != 0xFF && *v30 != 58 )
        {
LABEL_109:
          v50 = a1;
          v51 = 1;
          LODWORD(v39) = (_DWORD)v32;
          goto LABEL_116;
        }
      }
      goto LABEL_124;
    }
    icmp6_input(a1, a2);
  }
LABEL_125:
  qword_100804E30 = 0;
  word_100804E38 = 0;
  ip_data = 0;
  qword_100804E20 = 0;
  xmmword_100804E3C = 0u;
  byte_100804E4C = 0;
  *(_QWORD *)&dword_100804E5C = 0;
  qword_100804E54 = 0;
  byte_100804E64 = 0;
  return 0;
}
