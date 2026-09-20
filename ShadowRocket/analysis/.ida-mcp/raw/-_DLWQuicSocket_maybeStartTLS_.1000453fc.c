// -[DLWQuicSocket maybeStartTLS] @ 0x1000453fc
void __cdecl -[DLWQuicSocket maybeStartTLS](DLWQuicSocket *self, SEL a2)
{
  if ( (~self->flags & 0x1800) == 0 )
  {
    -[DLWQuicSocket setupQuicConnection](self, "setupQuicConnection");
    -[DLWQuicSocket setupTimer](self, "setupTimer");
    -[DLWQuicSocket flushEgress](self, "flushEgress");
  }
}
