// -[DLWLwipSocket sslWriteWithBuffer:length:] @ 0x100014a04
int __cdecl -[DLWLwipSocket sslWriteWithBuffer:length:](
        DLWLwipSocket *self,
        SEL a2,
        const void *a3,
        unsigned __int64 *a4)
{
  unsigned __int64 v5; // x23
  tcp_pcb *pcb4; // x21
  unsigned int var41; // w8
  char v11; // w25
  unsigned __int64 v12; // x24
  unsigned __int64 v13; // x27
  __int64 v14; // x3
  __int64 v15; // x0
  __int64 v16; // x2
  __int64 v17; // x0
  id v18; // x20

  if ( !a4 )
    return 0;
  v5 = *a4;
  if ( !*a4 )
    return 0;
  pcb4 = self->pcb4;
  if ( pcb4 )
  {
    if ( !a3 )
      goto LABEL_22;
  }
  else
  {
    pcb4 = self->pcb6;
    if ( !a3 )
    {
LABEL_22:
      *a4 = 0;
      return -9806;
    }
  }
  if ( !pcb4 )
    goto LABEL_22;
  var41 = pcb4->var41;
  if ( pcb4->var41 )
  {
    v11 = 0;
    v12 = 0;
    while ( 1 )
    {
      v13 = v5 - v12 >= var41 ? var41 : v5 - v12;
      v14 = v5 - v12 <= var41 ? 1LL : 3LL;
      v15 = tcp_write(pcb4, (char *)a3 + v12, (unsigned __int16)v13, v14);
      if ( (_DWORD)v15 )
        break;
      v12 += v13;
      if ( v12 >= v5 )
        goto LABEL_26;
      var41 = pcb4->var41;
      v11 = 1;
      if ( !pcb4->var41 )
        goto LABEL_25;
    }
    v16 = v15;
    if ( (unsigned __int8)v15 != 255 )
      goto LABEL_28;
  }
  else
  {
    v12 = 0;
    v11 = 0;
  }
LABEL_25:
  if ( (v11 & 1) != 0 )
  {
LABEL_26:
    v17 = tcp_output(pcb4);
    if ( (_DWORD)v17 )
    {
      v16 = v17;
LABEL_28:
      *a4 = v12;
      v18 = objc_retainAutoreleasedReturnValue(-[DLWLwipSocket lwipErrorWithErrno:](self, "lwipErrorWithErrno:", v16));
      -[DLWLwipSocket closeWithError:](self, "closeWithError:", v18);
      objc_release(v18);
      return -9806;
    }
  }
  *a4 = v12;
  if ( v12 == v5 )
    return 0;
  else
    return -9803;
}
