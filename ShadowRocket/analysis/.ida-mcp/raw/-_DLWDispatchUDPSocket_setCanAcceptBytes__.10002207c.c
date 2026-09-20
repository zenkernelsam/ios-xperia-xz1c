// -[DLWDispatchUDPSocket setCanAcceptBytes:] @ 0x10002207c size=0x20
void __cdecl -[DLWDispatchUDPSocket setCanAcceptBytes:](DLWDispatchUDPSocket *self, SEL a2, bool a3)
{
  int v3; // w9

  if ( a3 )
    v3 = 4;
  else
    v3 = 0;
  self->flags = self->flags & 0xFFFFFFFB | v3;
}