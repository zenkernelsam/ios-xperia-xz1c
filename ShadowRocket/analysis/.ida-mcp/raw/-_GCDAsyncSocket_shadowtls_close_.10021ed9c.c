// -[GCDAsyncSocket shadowtls_close] @ 0x10021ed9c
void __cdecl -[GCDAsyncSocket shadowtls_close](GCDAsyncSocket *self, SEL a2)
{
  unsigned int flags; // w8

  flags = self->flags;
  if ( (flags & 0x80000) != 0 )
  {
    self->flags = flags | 0x100000;
    -[GCDAsyncSocket openssl_close](self, "openssl_close");
    -[GCDAsyncSocket ssl_close](self, "ssl_close");
    self->flags &= ~0x100000u;
  }
}
