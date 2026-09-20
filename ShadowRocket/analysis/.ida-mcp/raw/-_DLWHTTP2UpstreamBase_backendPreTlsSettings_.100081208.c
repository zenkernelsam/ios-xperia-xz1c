// -[DLWHTTP2UpstreamBase backendPreTlsSettings] @ 0x100081208
id __cdecl -[DLWHTTP2UpstreamBase backendPreTlsSettings](DLWHTTP2UpstreamBase *self, SEL a2)
{
  NSString *v2; // x0
  NSString *v3; // x20
  const __CFString *v4; // x8
  NSNumber *v5; // x21
  NSDictionary *v6; // x19
  _QWORD v8[2]; // [xsp+8h] [xbp-48h] BYREF
  _QWORD v9[2]; // [xsp+18h] [xbp-38h] BYREF

  v8[0] = kCFStreamSSLPeerName;
  v2 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase host](self, "host"));
  v3 = v2;
  v4 = &stru_100735290;
  if ( v2 )
    v4 = (const __CFString *)v2;
  v9[0] = v4;
  v8[1] = CFSTR("GCDAsyncSocketUseOpenSSLForTLS");
  v5 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
  v9[1] = v5;
  v6 = objc_retainAutoreleasedReturnValue(
         +[NSDictionary dictionaryWithObjects:forKeys:count:](
           &OBJC_CLASS___NSDictionary,
           "dictionaryWithObjects:forKeys:count:",
           v9,
           v8,
           2));
  objc_release(v5);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v6);
}
