// _tcp_fasttmr @ 0x100442628
__int64 tcp_fasttmr()
{
  __int64 v0; // x19
  __int64 v1; // x23
  __int16 v2; // w8
  __int64 result; // x0

  ++byte_1008045D8;
  v0 = tcp_active_pcbs;
  if ( tcp_active_pcbs )
  {
    while ( 1 )
    {
      if ( *(unsigned __int8 *)(v0 + 86) == (unsigned __int8)byte_1008045D8 )
      {
        v1 = *(_QWORD *)(v0 + 56);
LABEL_12:
        v0 = v1;
        if ( !v1 )
          return result;
      }
      else
      {
        *(_BYTE *)(v0 + 86) = byte_1008045D8;
        v2 = *(_WORD *)(v0 + 82);
        if ( (v2 & 1) != 0 )
        {
          *(_WORD *)(v0 + 82) = v2 | 2;
          result = tcp_output(v0);
          v2 = *(_WORD *)(v0 + 82) & 0xFFFC;
          *(_WORD *)(v0 + 82) = v2;
        }
        if ( (v2 & 8) != 0 )
        {
          *(_WORD *)(v0 + 82) = v2 & 0xFFF7;
          result = sub_100443824(v0);
        }
        v1 = *(_QWORD *)(v0 + 56);
        if ( !*(_QWORD *)(v0 + 192) )
          goto LABEL_12;
        tcp_active_pcbs_changed = 0;
        result = tcp_process_refused_data(v0);
        if ( !tcp_active_pcbs_changed )
          goto LABEL_12;
        v0 = tcp_active_pcbs;
        if ( !tcp_active_pcbs )
          return result;
      }
    }
  }
  return result;
}
