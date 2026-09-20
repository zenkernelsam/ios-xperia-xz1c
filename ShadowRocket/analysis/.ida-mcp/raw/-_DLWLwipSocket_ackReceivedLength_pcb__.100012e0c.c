// -[DLWLwipSocket ackReceivedLength:pcb:] @ 0x100012e0c size=0x50
void __cdecl -[DLWLwipSocket ackReceivedLength:pcb:](DLWLwipSocket *self, SEL a2, unsigned __int64 a3, tcp_pcb *a4)
{
  unsigned __int64 v5; // x20
  __int64 v6; // x21

  if ( a3 && a4 )
  {
    v5 = a3;
    do
    {
      if ( v5 >= 0xFFFF )
        v6 = 0xFFFF;
      else
        v6 = v5;
      tcp_recved(a4, v6);
      v5 -= v6;
    }
    while ( v5 );
  }
}