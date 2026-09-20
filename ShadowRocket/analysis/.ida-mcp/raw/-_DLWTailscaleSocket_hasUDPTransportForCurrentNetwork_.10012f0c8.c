// -[DLWTailscaleSocket hasUDPTransportForCurrentNetwork] @ 0x10012f0c8
bool __cdecl -[DLWTailscaleSocket hasUDPTransportForCurrentNetwork](DLWTailscaleSocket *self, SEL a2)
{
  DLWInterfaceManager *v3; // x19
  unsigned int v4; // w21
  unsigned int v5; // w0
  int udp4Sock; // w8
  bool v7; // w21

  v3 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
  v4 = -[DLWInterfaceManager supportsIPv4](v3, "supportsIPv4");
  v5 = -[DLWInterfaceManager supportsIPv6](v3, "supportsIPv6");
  if ( !v4 )
  {
    if ( (v5 & 1) == 0 && (self->_udp4Sock & 0x80000000) == 0 )
    {
      v7 = 1;
      goto LABEL_9;
    }
LABEL_8:
    v7 = self->_udp6Sock >= 0;
    goto LABEL_9;
  }
  udp4Sock = self->_udp4Sock;
  v7 = udp4Sock >= 0;
  if ( udp4Sock < 0 && ((v5 ^ 1) & 1) == 0 )
    goto LABEL_8;
LABEL_9:
  objc_release(v3);
  return v7;
}
