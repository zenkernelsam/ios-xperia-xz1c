// -[DLWDotSocket backendPreTlsSettings] @ 0x100178320 size=0x16c
id __cdecl -[DLWDotSocket backendPreTlsSettings](DLWDotSocket *self, SEL a2)
{
  DLWDNSServer *v3; // x21
  id v4; // x19
  DLWDNSServer *v5; // x22
  NSNumber *v6; // x21
  NSArray *v7; // x23
  NSDictionary *v8; // x20
  const __CFString *v10; // [xsp+0h] [xbp-70h] BYREF
  _QWORD v11[3]; // [xsp+8h] [xbp-68h] BYREF
  _QWORD v12[3]; // [xsp+20h] [xbp-50h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer peer](v3, "peer"));
  objc_release(v3);
  v12[0] = v4;
  v11[0] = kCFStreamSSLPeerName;
  v11[1] = CFSTR("GCDAsyncSocketSSLAllowInsecure");
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v6 = objc_retainAutoreleasedReturnValue(
         +[NSNumber numberWithBool:](
           &OBJC_CLASS___NSNumber,
           "numberWithBool:",
           -[DLWDNSServer skipCertVerify](v5, "skipCertVerify")));
  v12[1] = v6;
  v11[2] = CFSTR("GCDAsyncSocketSSLALPNProtocols");
  v10 = CFSTR("dot");
  v7 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v10, 1));
  v12[2] = v7;
  v8 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObjects:forKeys:count:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObjects:forKeys:count:",
           v12,
           v11,
           3));
  objc_release(v7);
  objc_release(v6);
  objc_release(v5);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v8);
}