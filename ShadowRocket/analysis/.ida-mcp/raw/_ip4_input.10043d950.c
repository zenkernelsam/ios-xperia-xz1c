// _ip4_input @ 0x10043d950
__int64 __fastcall ip4_input(__int64 a1, __int64 a2)
{
  __int64 v3; // x22
  unsigned __int8 v5; // w24
  __int64 v6; // x21
  __int64 v8; // x25
  _QWORD *v9; // x21

  v3 = *(_QWORD *)(a1 + 8);
  if ( (*(_BYTE *)v3 & 0xF0) != 0x40 )
    goto LABEL_28;
  v5 = 4 * *(_BYTE *)v3;
  v6 = bswap32(*(unsigned __int16 *)(v3 + 2)) >> 16;
  if ( (unsigned int)v6 < *(unsigned __int16 *)(a1 + 16) )
    pbuf_realloc(a1, v6);
  if ( *(unsigned __int16 *)(a1 + 18) < (unsigned int)v5 )
    goto LABEL_28;
  if ( v5 < 0x14u || (unsigned int)v6 > *(unsigned __int16 *)(a1 + 16) )
    goto LABEL_28;
  LODWORD(qword_100804E54) = *(_DWORD *)(v3 + 16);
  byte_100804E68 = 0;
  *(__int64 *)((char *)&qword_100804E54 + 4) = 0;
  *(_QWORD *)((char *)&dword_100804E5C + 1) = 0;
  LODWORD(xmmword_100804E3C) = *(_DWORD *)(v3 + 12);
  byte_100804E50 = 0;
  *(_QWORD *)((char *)&xmmword_100804E3C + 9) = 0;
  *(_QWORD *)((char *)&xmmword_100804E3C + 4) = 0;
  if ( (qword_100804E54 & 0xF0) == 0xE0 )
  {
    if ( (*(_BYTE *)(a2 + 211) & 1) == 0 || (v8 = a2, !*(_DWORD *)(a2 + 8)) )
LABEL_19:
      v8 = 0;
  }
  else
  {
    v8 = a2;
    if ( !(unsigned int)sub_10043DB3C(a2) )
    {
      v8 = 0;
      if ( (unsigned __int8)qword_100804E54 != 127 )
      {
        v9 = (_QWORD *)netif_list;
        if ( netif_list )
        {
          while ( v9 == (_QWORD *)a2 || !(unsigned int)sub_10043DB3C(v9) )
          {
            v9 = (_QWORD *)*v9;
            if ( !v9 )
              goto LABEL_19;
          }
          v8 = (__int64)v9;
        }
      }
    }
  }
  if ( (unsigned int)ip4_addr_isbroadcast_u32((unsigned int)xmmword_100804E3C, a2)
    || (xmmword_100804E3C & 0xF0) == 0xE0
    || !v8 && ((*(char *)(a2 + 211) & 0x80000000) == 0 || (v8 = a2, *(_BYTE *)(v3 + 9) != 6))
    || (*(_WORD *)(v3 + 6) & 0xFF3F) != 0 )
  {
LABEL_28:
    pbuf_free(a1);
  }
  else
  {
    ip_data = v8;
    qword_100804E20 = a2;
    qword_100804E28 = v3;
    word_100804E38 = 4 * (*(_BYTE *)v3 & 0xF);
    pbuf_remove_header(a1, v5);
    if ( *(_BYTE *)(v3 + 9) == 6 )
      tcp_input(a1, a2);
    else
      pbuf_free(a1);
    word_100804E38 = 0;
    LODWORD(xmmword_100804E3C) = 0;
    LODWORD(qword_100804E54) = 0;
    qword_100804E20 = 0;
    qword_100804E28 = 0;
    ip_data = 0;
  }
  return 0;
}
