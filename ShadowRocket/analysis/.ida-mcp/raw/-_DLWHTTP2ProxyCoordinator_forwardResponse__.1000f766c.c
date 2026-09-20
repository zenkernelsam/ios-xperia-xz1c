// -[DLWHTTP2ProxyCoordinator forwardResponse:] @ 0x1000f766c
void __cdecl -[DLWHTTP2ProxyCoordinator forwardResponse:](DLWHTTP2ProxyCoordinator *self, SEL a2, id a3)
{
  if ( self->_upstreamConnection )
    -[DLWHTTP2ProxyCoordinator forwardHTTP2Response:](self, "forwardHTTP2Response:", a3);
}
