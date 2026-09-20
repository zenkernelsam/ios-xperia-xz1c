// -[DLWMasqueSocket relaySocketDidClose:] @ 0x1000322c4
void __cdecl -[DLWMasqueSocket relaySocketDidClose:](DLWMasqueSocket *self, SEL a2, id a3)
{
  if ( self->_relaySocket == a3 && (id)-[DLWMasqueSocket sessionState](self, "sessionState") != (id)3 )
    -[DLWMasqueSocket closeWithReason:](self, "closeWithReason:", CFSTR("relay socket closed"));
}
