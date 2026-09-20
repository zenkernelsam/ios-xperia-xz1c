// -[DLWChainBackend backendHandshake] @ 0x10010e4bc size=0x6c
bool __cdecl -[DLWChainBackend backendHandshake](DLWChainBackend *self, SEL a2)
{
  $A4D6745BBCBEA68A2DC7D5FC40454489 *p_handshaked; // x20
  unsigned int v4; // w0

  p_handshaked = &self->handshaked;
  if ( self->handshaked.forawrd
    || (v4 = (unsigned int)-[DLWBackend backendHandshake](self->_forward, "backendHandshake"),
        p_handshaked->forawrd = v4,
        v4) )
  {
    if ( p_handshaked->backend )
    {
      LOBYTE(v4) = 1;
    }
    else
    {
      LOBYTE(v4) = (unsigned __int8)-[DLWBackend backendHandshake](self->_backend, "backendHandshake");
      p_handshaked->backend = v4;
    }
  }
  return v4;
}