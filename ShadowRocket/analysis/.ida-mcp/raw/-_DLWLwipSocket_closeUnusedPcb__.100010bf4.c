// -[DLWLwipSocket closeUnusedPcb:] @ 0x100010bf4 size=0x50
void __cdecl -[DLWLwipSocket closeUnusedPcb:](DLWLwipSocket *self, SEL a2, tcp_pcb *a3)
{
  if ( self->pcb4 != a3 )
    -[DLWLwipSocket closePcb:](self, "closePcb:");
  if ( self->pcb6 != a3 )
    -[DLWLwipSocket closePcb:](self, "closePcb:");
}