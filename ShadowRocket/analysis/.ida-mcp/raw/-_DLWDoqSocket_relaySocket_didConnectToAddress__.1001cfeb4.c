// -[DLWDoqSocket relaySocket:didConnectToAddress:] @ 0x1001cfeb4 size=0x58
void __cdecl -[DLWDoqSocket relaySocket:didConnectToAddress:](DLWDoqSocket *self, SEL a2, id a3, id a4)
{
  self->flags = self->flags & 0xFFFFFEF7 | 8;
  -[DLWDNSBaseSocket setConnected:](self, "setConnected:", 1, a4);
  -[DLWDoqSocket generateFakeAddress](self, "generateFakeAddress");
  -[DLWDoqSocket setupTimer](self, "setupTimer");
  -[DLWDoqSocket setupQuic](self, "setupQuic");
  -[DLWDoqSocket flushEgress](self, "flushEgress");
}