// -[DLWHTTP2ProxyCoordinator suspendReading] @ 0x1000f7164
void __cdecl -[DLWHTTP2ProxyCoordinator suspendReading](DLWHTTP2ProxyCoordinator *self, SEL a2)
{
  DLWHTTP2UpstreamConnection *upstreamConnection; // x0

  upstreamConnection = self->_upstreamConnection;
  if ( upstreamConnection )
    -[DLWHTTP2UpstreamConnection suspendReading](upstreamConnection, "suspendReading");
}
