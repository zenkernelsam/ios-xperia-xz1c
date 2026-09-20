// -[DLWUdpRuleMeta domain] @ 0x1001b57fc
NSString *__cdecl -[DLWUdpRuleMeta domain](DLWUdpRuleMeta *self, SEL a2)
{
  unsigned __int64 v3; // x0
  NSString *domain; // x8
  int v6; // w20
  unsigned __int8 *v7; // x0
  int port; // w8
  bool v9; // zf
  __int64 sni; // x0
  __int64 v11; // x20
  DLWLogger *v12; // x21
  DLWLogger *v13; // x20
  NSString *v14; // x0
  NSString *v15; // x8
  _BYTE __dst[256]; // [xsp+18h] [xbp-128h] BYREF

  if ( !self->_once )
  {
    self->_once = 1;
    v3 = -[NSData udpPayloadLength](self->_packet, "udpPayloadLength");
    if ( v3 > 0x13 )
    {
      v6 = v3;
      v7 = -[NSData udpPayloadBytes](self->_packet, "udpPayloadBytes");
      port = self->_port;
      v9 = port == 443 || port == 8443;
      if ( v9 || *v7 >= 0xC0u )
      {
        domain = self->_domain;
        if ( domain )
        {
          self->_quicMatched = 1;
          return objc_autoreleaseReturnValue(objc_retain(domain));
        }
        sni = quic_extract_sni((int)v7, v6, __dst);
        if ( (_DWORD)sni )
        {
          if ( byte_100804E10 )
          {
            v11 = sni;
            v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            -[DLWLogger log:format:](
              v12,
              "log:format:",
              3,
              CFSTR("udp tunnel tls sniffer catch domain %@ => %d"),
              self->_host,
              v11);
            objc_release(v12);
          }
        }
        else
        {
          if ( byte_100804E10 )
          {
            v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            -[DLWLogger log:format:](
              v13,
              "log:format:",
              3,
              CFSTR("udp tunnel tls sniffer catch domain %@ => %s"),
              self->_host,
              __dst);
            objc_release(v13);
          }
          v14 = objc_retainAutoreleasedReturnValue(
                  +[NSString stringWithCString:encoding:](
                    &OBJC_CLASS___NSString,
                    "stringWithCString:encoding:",
                    __dst,
                    4));
          v15 = self->_domain;
          self->_domain = v14;
          objc_release(v15);
          self->_quicMatched = 1;
        }
      }
    }
  }
  domain = self->_domain;
  return objc_autoreleaseReturnValue(objc_retain(domain));
}
