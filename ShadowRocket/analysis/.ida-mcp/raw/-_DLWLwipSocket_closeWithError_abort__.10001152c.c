// -[DLWLwipSocket closeWithError:abort:] @ 0x10001152c size=0xd8
void __cdecl -[DLWLwipSocket closeWithError:abort:](DLWLwipSocket *self, SEL a2, id a3, bool a4)
{
  id v6; // x19
  unsigned int v7; // w8
  __int64 v8; // x21
  bool v9; // zf
  tcp_pcb *pcb4; // x0
  tcp_pcb *pcb6; // x0

  v6 = objc_retain(a3);
  if ( a4 )
  {
    v7 = self->flags & 2;
    if ( v7 )
      v8 = 2;
    else
      v8 = 1;
    if ( self->lwipCallbackDepth )
      v9 = v7 == 0;
    else
      v9 = 1;
    if ( !v9 && (self->pcb4 || self->pcb6) )
      self->didAbortInLwipCallback = 1;
    -[DLWLwipSocket removeTCPFlowForPcb:](self, "removeTCPFlowForPcb:");
    -[DLWLwipSocket removeTCPFlowForPcb:](self, "removeTCPFlowForPcb:", self->pcb6);
    pcb4 = self->pcb4;
    if ( pcb4 )
    {
      sub_10001040C(pcb4, v8);
      self->pcb4 = 0;
    }
    pcb6 = self->pcb6;
    if ( pcb6 )
    {
      sub_10001040C(pcb6, v8);
      self->pcb6 = 0;
    }
    -[DLWLwipSocket completeCloseWithError:](self, "completeCloseWithError:", v6);
  }
  else if ( (self->flags & 0x400) == 0 )
  {
    -[DLWLwipSocket startGracefulCloseWithError:](self, "startGracefulCloseWithError:", v6);
  }
  objc_release(v6);
}