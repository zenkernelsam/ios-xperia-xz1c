// -[DLWQuicSocket notifyDidHandshake] @ 0x10003e04c
void __cdecl -[DLWQuicSocket notifyDidHandshake](DLWQuicSocket *self, SEL a2)
{
  -[DLWQuicSocket didHandshake](self, "didHandshake");
  -[DLWQuicSocket flushEgress](self, "flushEgress");
}
