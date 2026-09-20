// -[DLWDoqSocket isHandshaked] @ 0x1001cd5dc size=0x3c
bool __cdecl -[DLWDoqSocket isHandshaked](DLWDoqSocket *self, SEL a2)
{
  unsigned __int64 v3; // x0

  LODWORD(v3) = -[DLWDNSBaseSocket connected](self, "connected");
  if ( (_DWORD)v3 )
  {
    v3 = -[DLWDoqSocket handshakes](self, "handshakes");
    if ( v3 )
      LOBYTE(v3) = !-[DLWDNSBaseSocket pending](self, "pending");
  }
  return v3;
}