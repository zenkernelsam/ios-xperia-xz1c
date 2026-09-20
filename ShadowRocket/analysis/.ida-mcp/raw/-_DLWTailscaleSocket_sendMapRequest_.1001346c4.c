// -[DLWTailscaleSocket sendMapRequest] @ 0x1001346c4
void __cdecl -[DLWTailscaleSocket sendMapRequest](DLWTailscaleSocket *self, SEL a2)
{
  _BOOL4 pendingEndpointMapRequest; // w23
  id v4; // x20

  if ( !self->_mapSent )
  {
    -[DLWTailscaleSocket prepareUDPTransportForCurrentNetwork](self, "prepareUDPTransportForCurrentNetwork");
    pendingEndpointMapRequest = self->_pendingEndpointMapRequest;
    v4 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket buildMapRequestBody](self, "buildMapRequestBody"));
    if ( v4 )
    {
      -[DLWTailscaleSocket submitHTTP2RequestWithPath:bodyData:stream:includeLBHeader:](
        self,
        "submitHTTP2RequestWithPath:bodyData:stream:includeLBHeader:",
        "/machine/map",
        v4,
        &self->_mapStream,
        1);
      self->_mapSent = 1;
      -[DLWTailscaleSocket updateControlWatchdogTimer](self, "updateControlWatchdogTimer");
      if ( pendingEndpointMapRequest )
        self->_pendingEndpointMapRequest = 0;
    }
    else
    {
      -[DLWTailscaleSocket closeWithReason:](self, "closeWithReason:", CFSTR("map request build failed"));
    }
    objc_release(v4);
  }
}
