// -[DLWLwipSocket closePcbGracefully:error:] @ 0x100011804 size=0x154
bool __cdecl -[DLWLwipSocket closePcbGracefully:error:](DLWLwipSocket *self, SEL a2, tcp_pcb **a3, id *a4)
{
  tcp_pcb *v5; // x19
  __int64 v8; // x0
  __int64 v9; // x23

  if ( !a3 )
    return 1;
  v5 = *a3;
  if ( *a3 )
  {
    -[DLWLwipSocket removeTCPFlowForPcb:](self, "removeTCPFlowForPcb:", *a3);
    tcp_arg(v5, 0);
    tcp_err(v5, 0);
    tcp_recv(v5, 0);
    tcp_sent(v5, 0);
    tcp_poll(v5, 0, 0);
    v8 = tcp_close(v5);
    if ( (_DWORD)v8 == -1 )
    {
      tcp_output(v5);
      tcp_arg(v5, self);
      tcp_err(v5, sub_1000108B8);
      tcp_recv(v5, sub_100010874);
      tcp_sent(v5, sub_100010860);
      tcp_poll(v5, sub_1000108C8, 1);
      return 0;
    }
    v9 = v8;
    if ( (_BYTE)v8 )
    {
      if ( self->lwipCallbackDepth )
        self->didAbortInLwipCallback = 1;
      tcp_abort(v5);
      *a3 = 0;
      if ( a4 )
        *a4 = objc_autorelease(objc_retainAutoreleasedReturnValue(-[DLWLwipSocket lwipErrorWithErrno:](self, "lwipErrorWithErrno:", v9)));
    }
    else
    {
      *a3 = 0;
    }
  }
  return 1;
}