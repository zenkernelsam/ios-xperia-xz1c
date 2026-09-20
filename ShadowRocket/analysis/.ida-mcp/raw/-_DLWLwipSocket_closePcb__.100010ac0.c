// -[DLWLwipSocket closePcb:] @ 0x100010ac0 size=0x64
void __cdecl -[DLWLwipSocket closePcb:](DLWLwipSocket *self, SEL a2, tcp_pcb *a3)
{
  tcp_pcb **p_pcb4; // x21
  tcp_pcb *v6; // x0
  tcp_pcb **p_pcb6; // x19
  tcp_pcb *pcb6; // t1

  -[DLWLwipSocket removeTCPFlowForPcb:](self, "removeTCPFlowForPcb:");
  p_pcb4 = &self->pcb4;
  if ( self->pcb4 == a3 )
  {
    if ( !a3 )
      return;
    goto LABEL_8;
  }
  pcb6 = self->pcb6;
  p_pcb6 = &self->pcb6;
  v6 = pcb6;
  if ( pcb6 == a3 && v6 != 0 )
  {
    p_pcb4 = p_pcb6;
LABEL_8:
    sub_10001040C();
    *p_pcb4 = 0;
  }
}