// -[DLWTailscaleSocket udpReadBuffer] @ 0x10012d1d0
id __cdecl -[DLWTailscaleSocket udpReadBuffer](DLWTailscaleSocket *self, SEL a2)
{
  NSMutableData *udpReadBuffer; // x0
  unsigned int v4; // w0
  __int64 v5; // x8
  __int64 v6; // x8
  __int64 v7; // x2
  NSMutableData *v8; // x0
  NSMutableData *v9; // x8

  udpReadBuffer = self->_udpReadBuffer;
  if ( !udpReadBuffer )
  {
    v4 = -[DLWLowSocket mtu](self, "mtu");
    if ( v4 <= 0x700 )
      LODWORD(v5) = 1792;
    else
      LODWORD(v5) = v4;
    if ( (unsigned int)v5 >= 0xFF00 )
      v5 = 65280;
    else
      v5 = (unsigned int)v5;
    v6 = v5 + 256;
    if ( v4 )
      v7 = v6;
    else
      v7 = 2048;
    v8 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", v7));
    v9 = self->_udpReadBuffer;
    self->_udpReadBuffer = v8;
    objc_release(v9);
    udpReadBuffer = self->_udpReadBuffer;
  }
  return objc_retainAutoreleaseReturnValue(udpReadBuffer);
}
