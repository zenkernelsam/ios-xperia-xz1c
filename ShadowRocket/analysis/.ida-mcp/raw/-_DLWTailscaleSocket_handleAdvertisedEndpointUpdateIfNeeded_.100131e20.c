// -[DLWTailscaleSocket handleAdvertisedEndpointUpdateIfNeeded] @ 0x100131e20
void __cdecl -[DLWTailscaleSocket handleAdvertisedEndpointUpdateIfNeeded](DLWTailscaleSocket *self, SEL a2)
{
  tailscale_client *tc; // x0
  DLWLogger *v4; // x20

  tc = self->_tc;
  if ( tc && (unsigned int)tailscale_client_take_advertised_endpoints_changed(tc, a2) )
  {
    if ( byte_100804E10 == 1 )
    {
      v4 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v4, "log:format:", 2, CFSTR("tailscale: advertised endpoints changed"));
      objc_release(v4);
    }
    self->_pendingEndpointMapRequest = 1;
    -[DLWTailscaleSocket requestFastTick](self, "requestFastTick");
  }
}
