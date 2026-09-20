// -[DLWTLSBackend startTLS:] @ 0x1000d88d4 size=0x30
bool __cdecl -[DLWTLSBackend startTLS:](DLWTLSBackend *self, SEL a2, id a3)
{
  self->ossl = -[DLWBackend sslContextWithSettings:](self, "sslContextWithSettings:", a3);
  return 1;
}