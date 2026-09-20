// -[DLWMasqueSocket clampMasqueMTU] @ 0x100030514
void __cdecl -[DLWMasqueSocket clampMasqueMTU](DLWMasqueSocket *self, SEL a2)
{
  if ( !-[DLWLowSocket mtu](self, "mtu") || (unsigned int)-[DLWLowSocket mtu](self, "mtu") >= 0x501 )
    -[DLWLowSocket setMtu:](self, "setMtu:", 1280);
}
