// -[DLWHTTP2ProxyCoordinator resumeReading] @ 0x1000f7174
void __cdecl -[DLWHTTP2ProxyCoordinator resumeReading](DLWHTTP2ProxyCoordinator *self, SEL a2)
{
  DLWHTTP2UpstreamConnection *upstreamConnection; // x0

  upstreamConnection = self->_upstreamConnection;
  if ( upstreamConnection )
    -[DLWHTTP2UpstreamConnection resumeReading](upstreamConnection, "resumeReading");
}
