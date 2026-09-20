// _tcp_input @ 0x100443f78
__int64 __fastcall tcp_input(__int64 a1)
{
  unsigned __int64 v2; // x1
  unsigned __int16 v3; // w23
  __int64 v4; // x0
  unsigned __int16 v5; // w11
  __int64 result; // x0
  __int64 v7; // x12
  unsigned int v8; // w8
  unsigned int v9; // w6
  unsigned int v10; // w8
  unsigned int v11; // w5
  int8x8_t v12; // d0
  unsigned int v13; // w9
  int v14; // w10
  __int64 v15; // x16
  __int64 v16; // x20
  __int64 v17; // x30
  __int64 v18; // x28
  int v19; // w30
  int v20; // w30
  int v21; // w30
  __int64 v22; // x0
  int v23; // w22
  int v24; // w22
  __int64 v25; // x12
  __int64 v26; // x13
  __int64 v27; // x14
  __int64 v28; // x15
  __int64 v29; // x20
  __int64 v30; // x16
  int v31; // w20
  int v32; // w20
  int v33; // w20
  int v34; // w8
  int v36; // w17
  _BOOL4 v37; // w8
  __int64 v38; // x0
  unsigned int (__fastcall *v39)(_QWORD, __int64); // x8
  __int64 (__fastcall *v40)(_QWORD, __int64); // x8
  int v41; // w0
  void (__fastcall *v42)(_QWORD, __int64); // x8
  __int64 v43; // x8
  int v44; // w8
  unsigned int (__fastcall *v45)(_QWORD, __int64, _QWORD, _QWORD); // x8

  qword_1008045E0 = *(_QWORD *)(a1 + 8);
  if ( *(unsigned __int16 *)(a1 + 18) < 0x14u )
    return pbuf_free(a1);
  if ( byte_100804E68 == 6 )
    goto LABEL_3;
  if ( ip4_addr_isbroadcast_u32(dword_100804E54, ip_data) )
    return pbuf_free(a1);
  if ( byte_100804E68 == 6 )
  {
LABEL_3:
    if ( (unsigned __int8)dword_100804E54 == 0xFF )
      return pbuf_free(a1);
  }
  else if ( (dword_100804E54 & 0xF0) == 0xE0 )
  {
    return pbuf_free(a1);
  }
  v2 = (*(unsigned __int16 *)(qword_1008045E0 + 12) >> 2) & 0x3C;
  if ( (unsigned int)v2 < 0x14 || (unsigned int)v2 > *(unsigned __int16 *)(a1 + 16) )
    return pbuf_free(a1);
  word_1008045E8 = ((*(_WORD *)(qword_1008045E0 + 12) >> 2) & 0x3C) - 20;
  qword_1008045F0 = 0;
  if ( *(unsigned __int16 *)(a1 + 18) >= (unsigned int)v2 )
  {
    word_1008045F8 = v2 - 20;
    pbuf_remove_header(a1, v2);
    v5 = *(_WORD *)(a1 + 16);
  }
  else
  {
    pbuf_remove_header(a1, 0x14u);
    word_1008045F8 = *(_WORD *)(a1 + 18);
    v3 = word_1008045E8 - word_1008045F8;
    pbuf_remove_header(a1, (unsigned __int16)word_1008045F8);
    v4 = *(_QWORD *)a1;
    if ( *(unsigned __int16 *)(*(_QWORD *)a1 + 18LL) < (unsigned int)v3 )
      return pbuf_free(a1);
    qword_1008045F0 = *(_QWORD *)(v4 + 8);
    pbuf_remove_header(v4, v3);
    v5 = *(_WORD *)(a1 + 16) - v3;
    *(_WORD *)(a1 + 16) = v5;
  }
  v7 = qword_1008045E0;
  v8 = bswap32(*(unsigned __int16 *)qword_1008045E0);
  v9 = HIWORD(v8);
  *(_WORD *)qword_1008045E0 = HIWORD(v8);
  v10 = bswap32(*(unsigned __int16 *)(v7 + 2));
  v11 = HIWORD(v10);
  *(_WORD *)(v7 + 2) = HIWORD(v10);
  v12 = vrev32_s8(*(int8x8_t *)(v7 + 4));
  dword_1008045FC = v12.i32[0];
  *(int8x8_t *)(v7 + 4) = v12;
  dword_100804600 = v12.i32[1];
  *(_WORD *)(v7 + 14) = bswap32(*(unsigned __int16 *)(v7 + 14)) >> 16;
  v13 = *(unsigned __int16 *)(v7 + 12);
  byte_100804604 = BYTE1(v13) & 0x3F;
  word_100804606 = v5;
  LOWORD(v14) = v5;
  if ( ((v13 >> 8) & 3) != 0 )
  {
    v14 = v5 + 1;
    word_100804606 = v5 + 1;
    if ( (v14 & 0x10000) != 0 )
      return pbuf_free(a1);
  }
  v15 = tcp_active_pcbs;
  if ( !tcp_active_pcbs )
  {
LABEL_38:
    v22 = tcp_tw_pcbs;
    if ( !tcp_tw_pcbs )
    {
LABEL_59:
      v25 = tcp_listen_pcbs;
      if ( tcp_listen_pcbs )
      {
        v26 = 0;
        v27 = 0;
        v28 = 0;
        v29 = tcp_listen_pcbs;
        while ( 1 )
        {
          v30 = v28;
          v28 = v29;
          v31 = *(unsigned __int8 *)(v29 + 48);
          if ( !v31 || v31 == (unsigned __int8)(*(_BYTE *)(qword_100804E20 + 214) + 1) )
          {
            if ( (*(_BYTE *)(v28 + 77) & 1) != 0 )
            {
              v34 = *(unsigned __int8 *)(v28 + 20);
              if ( v34 == 46 || v34 == (unsigned __int8)byte_100804E68 )
              {
                v27 = v28;
                v26 = v30;
              }
            }
            else if ( *(unsigned __int16 *)(v28 + 78) == v11 )
            {
              v32 = *(unsigned __int8 *)(v28 + 20);
              if ( v32 == 46 )
                goto LABEL_86;
              if ( v32 == (unsigned __int8)byte_100804E68 )
              {
                v33 = *(_DWORD *)v28;
                if ( byte_100804E68 == 6 )
                {
                  if ( v33 == dword_100804E54
                    && *(_DWORD *)(v28 + 4) == unk_100804E58
                    && *(_DWORD *)(v28 + 8) == (_DWORD)qword_100804E5C
                    && __PAIR64__(*(unsigned __int8 *)(v28 + 16), *(_DWORD *)(v28 + 12)) == __PAIR64__(
                                                                                              (unsigned __int8)byte_100804E64,
                                                                                              HIDWORD(qword_100804E5C))
                    || !v33 && !*(_DWORD *)(v28 + 4) && !*(_DWORD *)(v28 + 8) && !*(_DWORD *)(v28 + 12) )
                  {
LABEL_86:
                    v36 = 0;
                    goto LABEL_88;
                  }
                }
                else if ( v33 == dword_100804E54 || !v33 )
                {
                  goto LABEL_86;
                }
              }
            }
          }
          v29 = *(_QWORD *)(v28 + 56);
          if ( !v29 )
          {
            v36 = 1;
            v30 = v28;
            v28 = 0;
            goto LABEL_88;
          }
        }
      }
      v30 = 0;
      v27 = 0;
      v26 = 0;
      v28 = 0;
      v36 = 1;
LABEL_88:
      v37 = v27 != 0;
      if ( (v36 & v37) != 0 )
        v38 = v27;
      else
        v38 = v28;
      if ( (v36 & v37) == 0 )
        v26 = v30;
      if ( v38 )
      {
        if ( v26 )
        {
          *(_QWORD *)(v26 + 56) = *(_QWORD *)(v38 + 56);
          *(_QWORD *)(v38 + 56) = v25;
          tcp_listen_pcbs = v38;
        }
        sub_100444828();
      }
      else if ( (v13 & 0x400) == 0 )
      {
        tcp_rst_netif(
          qword_100804E20,
          v12.u32[1],
          v12.i32[0] + (unsigned int)(unsigned __int16)v14,
          &dword_100804E54,
          &xmmword_100804E3C);
      }
      return pbuf_free(a1);
    }
    while ( 1 )
    {
      if ( *(_BYTE *)(v22 + 48)
        && *(unsigned __int8 *)(v22 + 48) != (unsigned __int8)(*(_BYTE *)(qword_100804E20 + 214) + 1)
        || *(unsigned __int16 *)(v22 + 80) != v9
        || *(unsigned __int16 *)(v22 + 78) != v11
        || *(unsigned __int8 *)(v22 + 44) != (unsigned __int8)byte_100804E50 )
      {
        goto LABEL_58;
      }
      v23 = *(_DWORD *)(v22 + 24);
      if ( byte_100804E50 == 6 )
      {
        if ( v23 != (_DWORD)xmmword_100804E3C
          || *(_QWORD *)(v22 + 28) != *(_QWORD *)((char *)&xmmword_100804E3C + 4)
          || __PAIR64__(*(unsigned __int8 *)(v22 + 40), *(_DWORD *)(v22 + 36)) != __PAIR64__(
                                                                                    (unsigned __int8)byte_100804E4C,
                                                                                    HIDWORD(xmmword_100804E3C)) )
        {
          goto LABEL_58;
        }
      }
      else if ( v23 != (_DWORD)xmmword_100804E3C )
      {
        goto LABEL_58;
      }
      if ( *(unsigned __int8 *)(v22 + 20) == (unsigned __int8)byte_100804E68 )
      {
        v24 = *(_DWORD *)v22;
        if ( byte_100804E68 == 6 )
        {
          if ( v24 == dword_100804E54
            && *(_DWORD *)(v22 + 4) == unk_100804E58
            && *(_QWORD *)(v22 + 8) == qword_100804E5C
            && *(unsigned __int8 *)(v22 + 16) == (unsigned __int8)byte_100804E64 )
          {
LABEL_109:
            sub_100444784();
            return pbuf_free(a1);
          }
        }
        else if ( v24 == dword_100804E54 )
        {
          goto LABEL_109;
        }
      }
LABEL_58:
      v22 = *(_QWORD *)(v22 + 56);
      if ( !v22 )
        goto LABEL_59;
    }
  }
  v16 = 0;
  v17 = tcp_active_pcbs;
  while ( 1 )
  {
    v18 = v16;
    v16 = v17;
    v19 = *(unsigned __int8 *)(v17 + 48);
    if ( v19 && v19 != (unsigned __int8)(*(_BYTE *)(qword_100804E20 + 214) + 1)
      || *(unsigned __int16 *)(v16 + 80) != v9
      || *(unsigned __int16 *)(v16 + 78) != v11
      || *(unsigned __int8 *)(v16 + 44) != (unsigned __int8)byte_100804E50 )
    {
      goto LABEL_37;
    }
    v20 = *(_DWORD *)(v16 + 24);
    if ( byte_100804E50 == 6 )
    {
      if ( v20 != (_DWORD)xmmword_100804E3C
        || *(_QWORD *)(v16 + 28) != *(_QWORD *)((char *)&xmmword_100804E3C + 4)
        || __PAIR64__(*(unsigned __int8 *)(v16 + 40), *(_DWORD *)(v16 + 36)) != __PAIR64__(
                                                                                  (unsigned __int8)byte_100804E4C,
                                                                                  HIDWORD(xmmword_100804E3C)) )
      {
        goto LABEL_37;
      }
    }
    else if ( v20 != (_DWORD)xmmword_100804E3C )
    {
      goto LABEL_37;
    }
    if ( *(unsigned __int8 *)(v16 + 20) == (unsigned __int8)byte_100804E68 )
    {
      v21 = *(_DWORD *)v16;
      if ( byte_100804E68 != 6 )
      {
        if ( v21 == dword_100804E54 )
          break;
        goto LABEL_37;
      }
      if ( v21 == dword_100804E54
        && *(_QWORD *)(v16 + 4) == unk_100804E58
        && __PAIR64__(*(unsigned __int8 *)(v16 + 16), *(_DWORD *)(v16 + 12)) == __PAIR64__(
                                                                                  (unsigned __int8)byte_100804E64,
                                                                                  HIDWORD(qword_100804E5C)) )
      {
        break;
      }
    }
LABEL_37:
    v17 = *(_QWORD *)(v16 + 56);
    if ( !v17 )
      goto LABEL_38;
  }
  if ( v18 )
  {
    *(_QWORD *)(v18 + 56) = *(_QWORD *)(v16 + 56);
    *(_QWORD *)(v16 + 56) = v15;
    tcp_active_pcbs = v16;
  }
  word_100804618 = v5;
  qword_100804608 = 0;
  qword_100804610 = a1;
  qword_100804620 = v7;
  qword_100804628 = 0;
  byte_100804630 = 0;
  word_100804632 = 0;
  if ( ((v13 >> 8) & 8) != 0 )
    *(_BYTE *)(a1 + 21) |= 1u;
  if ( *(_QWORD *)(v16 + 192)
    && ((unsigned int)tcp_process_refused_data(v16) == -13 || *(_QWORD *)(v16 + 192) && word_100804606) )
  {
    if ( !*(_WORD *)(v16 + 98) )
      tcp_send_empty_ack(v16);
    goto LABEL_124;
  }
  tcp_input_pcb = v16;
  if ( (unsigned int)sub_100444AA8(v16) == -13 )
    goto LABEL_124;
  if ( (byte_100804630 & 8) != 0 )
  {
    v42 = *(void (__fastcall **)(_QWORD, __int64))(v16 + 240);
    if ( v42 )
      v42(*(_QWORD *)(v16 + 64), 4294967282LL);
    tcp_pcb_remove(&tcp_active_pcbs, v16);
    tcp_free((_QWORD *)v16);
  }
  else
  {
    if ( word_100804632 )
    {
      v39 = *(unsigned int (__fastcall **)(_QWORD, __int64))(v16 + 208);
      if ( v39 && v39(*(_QWORD *)(v16 + 64), v16) == -13 )
        goto LABEL_124;
      word_100804632 = 0;
    }
    if ( (unsigned int)sub_1004450B8(v16) )
      goto LABEL_124;
    if ( qword_100804628 )
    {
      if ( (*(_WORD *)(v16 + 82) & 0x10) != 0 )
      {
        pbuf_free(qword_100804628);
        tcp_abort(v16);
        goto LABEL_124;
      }
      v40 = *(__int64 (__fastcall **)(_QWORD, __int64))(v16 + 216);
      if ( v40 )
        v41 = v40(*(_QWORD *)(v16 + 64), v16);
      else
        v41 = tcp_recv_null(0, v16, qword_100804628, 0);
      if ( v41 )
      {
        if ( (unsigned __int8)v41 == 243 )
          goto LABEL_124;
        *(_QWORD *)(v16 + 192) = qword_100804628;
      }
    }
    if ( (byte_100804630 & 0x20) == 0 )
      goto LABEL_135;
    v43 = *(_QWORD *)(v16 + 192);
    if ( v43 )
    {
      *(_BYTE *)(v43 + 21) |= 0x20u;
      goto LABEL_135;
    }
    v44 = *(unsigned __int16 *)(v16 + 96);
    if ( v44 != 0xFFFF )
      *(_WORD *)(v16 + 96) = v44 + 1;
    v45 = *(unsigned int (__fastcall **)(_QWORD, __int64, _QWORD, _QWORD))(v16 + 216);
    if ( !v45 || v45(*(_QWORD *)(v16 + 64), v16, 0, 0) != -13 )
    {
LABEL_135:
      tcp_input_pcb = 0;
      if ( !(unsigned int)sub_1004450B8(v16) )
        tcp_output(v16);
    }
  }
LABEL_124:
  tcp_input_pcb = 0;
  qword_100804628 = 0;
  result = qword_100804610;
  if ( qword_100804610 )
  {
    result = pbuf_free(qword_100804610);
    qword_100804610 = 0;
  }
  return result;
}
