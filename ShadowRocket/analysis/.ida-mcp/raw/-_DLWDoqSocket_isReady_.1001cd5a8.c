// -[DLWDoqSocket isReady] @ 0x1001cd5a8 size=0x34
bool __cdecl -[DLWDoqSocket isReady](DLWDoqSocket *self, SEL a2)
{
  _BOOL4 v3; // w0

  v3 = -[DLWDNSBaseSocket connected](self, "connected");
  if ( v3 )
    LOBYTE(v3) = -[DLWDoqSocket handshakes](self, "handshakes") != 0;
  return v3;
}