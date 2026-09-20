// -[DLWLwipSocket maybeStartTLS] @ 0x100013e34
void __cdecl -[DLWLwipSocket maybeStartTLS](DLWLwipSocket *self, SEL a2)
{
  NSDictionary *pendingTLSSettings; // x2

  if ( (self->flags & 0x1C0) == 0x40 && !-[DLWLwipSocket hasPendingPreTLSRequests](self, "hasPendingPreTLSRequests") )
  {
    if ( self->pendingTLSSettings )
      pendingTLSSettings = self->pendingTLSSettings;
    else
      pendingTLSSettings = (NSDictionary *)__NSDictionary0__;
    -[DLWLwipSocket startOpenSSLWithSettings:](self, "startOpenSSLWithSettings:", pendingTLSSettings);
  }
}
