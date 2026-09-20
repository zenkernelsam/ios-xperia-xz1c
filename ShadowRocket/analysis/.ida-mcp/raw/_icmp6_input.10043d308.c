// _icmp6_input @ 0x10043d308
__int64 __fastcall icmp6_input(__int64 a1, __int64 a2)
{
  __int64 v3; // x0
  int v6; // w8
  __int64 v7; // x0
  __int64 v8; // x21
  __int64 v9; // x8

  if ( *(unsigned __int16 *)(a1 + 18) <= 7u )
    goto LABEL_2;
  v6 = **(unsigned __int8 **)(a1 + 8);
  if ( (unsigned int)(v6 - 134) >= 4 )
  {
    if ( v6 == 128 )
    {
      if ( (unsigned __int8)qword_100804E54 != 0xFF )
      {
        v7 = pbuf_alloc(40, *(unsigned __int16 *)(a1 + 16), 640);
        if ( v7 )
        {
          v8 = v7;
          if ( (unsigned int)pbuf_copy(v7, a1) )
          {
            pbuf_free(a1);
            v3 = v8;
            return pbuf_free(v3);
          }
          v9 = *(_QWORD *)(v8 + 8);
          *(_BYTE *)v9 = -127;
          *(_WORD *)(v9 + 2) = 0;
          *(_WORD *)(*(_QWORD *)(v8 + 8) + 2LL) = ip6_chksum_pseudo(
                                                    v8,
                                                    58,
                                                    *(unsigned __int16 *)(v8 + 16),
                                                    &qword_100804E54,
                                                    &xmmword_100804E3C);
          ip6_output_if(v8, &qword_100804E54, &xmmword_100804E3C, 255, 0, 58, a2);
          pbuf_free(v8);
        }
      }
    }
    else if ( v6 == 2 )
    {
      return nd6_input(a1, a2);
    }
LABEL_2:
    v3 = a1;
    return pbuf_free(v3);
  }
  return nd6_input(a1, a2);
}
