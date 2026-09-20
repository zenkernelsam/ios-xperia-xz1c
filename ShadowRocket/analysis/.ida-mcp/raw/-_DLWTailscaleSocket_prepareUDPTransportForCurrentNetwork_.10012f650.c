// -[DLWTailscaleSocket prepareUDPTransportForCurrentNetwork] @ 0x10012f650
bool __cdecl -[DLWTailscaleSocket prepareUDPTransportForCurrentNetwork](DLWTailscaleSocket *self, SEL a2)
{
  DLWInterfaceManager *v3; // x20
  unsigned __int8 v4; // w21
  unsigned int v5; // w0
  unsigned int v6; // w22
  unsigned __int8 v7; // w21

  v3 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
  v4 = -[DLWInterfaceManager supportsIPv4](v3, "supportsIPv4");
  v5 = -[DLWInterfaceManager supportsIPv6](v3, "supportsIPv6");
  v6 = v5;
  if ( (v4 & 1) == 0 && v5 )
  {
    v7 = 0;
LABEL_5:
    v7 |= -[DLWTailscaleSocket setupUDP6Socket](self, "setupUDP6Socket");
    goto LABEL_6;
  }
  v7 = -[DLWTailscaleSocket setupUDPSocket](self, "setupUDPSocket");
  if ( v6 )
    goto LABEL_5;
LABEL_6:
  -[DLWTailscaleSocket refreshLocalEndpoints](self, "refreshLocalEndpoints");
  -[DLWTailscaleSocket updateLwipRoutingReady](self, "updateLwipRoutingReady");
  objc_release(v3);
  return v7 & 1;
}
