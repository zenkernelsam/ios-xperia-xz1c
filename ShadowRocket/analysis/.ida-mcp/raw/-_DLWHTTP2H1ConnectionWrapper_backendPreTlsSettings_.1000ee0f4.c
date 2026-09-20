// -[DLWHTTP2H1ConnectionWrapper backendPreTlsSettings] @ 0x1000ee0f4
id __cdecl -[DLWHTTP2H1ConnectionWrapper backendPreTlsSettings](DLWHTTP2H1ConnectionWrapper *self, SEL a2)
{
  NSArray *v3; // x20
  NSString *v4; // x21
  NSNumber *v5; // x22
  NSDictionary *v6; // x19
  const __CFString *v8; // [xsp+0h] [xbp-60h] BYREF
  _QWORD v9[3]; // [xsp+8h] [xbp-58h] BYREF
  _QWORD v10[3]; // [xsp+20h] [xbp-40h] BYREF

  v8 = CFSTR("http/1.1");
  v9[0] = CFSTR("GCDAsyncSocketSSLALPNProtocols");
  v3 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v8, 1));
  v10[0] = v3;
  v9[1] = kCFStreamSSLPeerName;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase host](self, "host"));
  v10[1] = v4;
  v9[2] = CFSTR("GCDAsyncSocketUseOpenSSLForTLS");
  v5 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
  v10[2] = v5;
  v6 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObjects:forKeys:count:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObjects:forKeys:count:",
           v10,
           v9,
           3));
  objc_release(v5);
  objc_release(v4);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v6);
}
