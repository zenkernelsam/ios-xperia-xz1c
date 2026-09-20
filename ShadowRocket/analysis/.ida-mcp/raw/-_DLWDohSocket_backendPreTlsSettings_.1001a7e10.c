// -[DLWDohSocket backendPreTlsSettings] @ 0x1001a7e10 size=0x1bc
id __cdecl -[DLWDohSocket backendPreTlsSettings](DLWDohSocket *self, SEL a2)
{
  void *v3; // x19
  DLWDNSServer *v4; // x21
  id v5; // x22
  NSNumber *v6; // x21
  DLWDNSServer *v7; // x22
  NSNumber *v8; // x21
  NSArray *v9; // x20
  _QWORD v11[2]; // [xsp+8h] [xbp-38h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer peer](v4, "peer"));
  objc_msgSend(v3, "setObject:forKey:", v5, kCFStreamSSLPeerName);
  objc_release(v5);
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 8));
  objc_msgSend(v3, "setObject:forKey:", v6, CFSTR("GCDAsyncSocketSSLProtocolVersionMin"));
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v8 = objc_retainAutoreleasedReturnValue(
         +[NSNumber numberWithBool:](
           &OBJC_CLASS___NSNumber,
           "numberWithBool:",
           -[DLWDNSServer skipCertVerify](v7, "skipCertVerify")));
  objc_msgSend(v3, "setObject:forKey:", v8, CFSTR("GCDAsyncSocketSSLAllowInsecure"));
  objc_release(v8);
  objc_release(v7);
  if ( (self->flags & 4) != 0 )
  {
    v11[0] = CFSTR("h2");
    v11[1] = CFSTR("http/1.1");
    v9 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v11, 2));
    objc_msgSend(v3, "setObject:forKey:", v9, CFSTR("GCDAsyncSocketSSLALPNProtocols"));
    objc_release(v9);
  }
  return objc_autoreleaseReturnValue(v3);
}