// -[DLWHTTP2UpstreamConnection backendPreTlsSettings] @ 0x1000fc424
id __cdecl -[DLWHTTP2UpstreamConnection backendPreTlsSettings](DLWHTTP2UpstreamConnection *self, SEL a2)
{
  NSArray *v3; // x20
  NSString *v4; // x0
  NSString *v5; // x21
  const __CFString *v6; // x8
  NSNumber *v7; // x22
  NSDictionary *v8; // x19
  _QWORD v10[2]; // [xsp+8h] [xbp-68h] BYREF
  _QWORD v11[3]; // [xsp+18h] [xbp-58h] BYREF
  _QWORD v12[3]; // [xsp+30h] [xbp-40h] BYREF

  v10[0] = CFSTR("h2");
  v10[1] = CFSTR("http/1.1");
  v11[0] = CFSTR("GCDAsyncSocketSSLALPNProtocols");
  v3 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v10, 2));
  v12[0] = v3;
  v11[1] = kCFStreamSSLPeerName;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase host](self, "host"));
  v5 = v4;
  v6 = &stru_100735290;
  if ( v4 )
    v6 = (const __CFString *)v4;
  v12[1] = v6;
  v11[2] = CFSTR("GCDAsyncSocketUseOpenSSLForTLS");
  v7 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
  v12[2] = v7;
  v8 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObjects:forKeys:count:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObjects:forKeys:count:",
           v12,
           v11,
           3));
  objc_release(v7);
  objc_release(v5);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v8);
}
