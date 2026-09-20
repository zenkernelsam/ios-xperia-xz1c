// -[DLWTailscaleTCPConnection tlsSettingsForTcpSocket:] @ 0x10013bd9c
id __cdecl -[DLWTailscaleTCPConnection tlsSettingsForTcpSocket:](DLWTailscaleTCPConnection *self, SEL a2, id a3)
{
  NSData *v4; // x19
  NSString *v5; // x20
  NSString *v6; // x19
  const __CFString *v7; // x8
  NSString *v8; // x0
  NSNumber *v9; // x22
  NSData *v10; // x23
  _QWORD *v11; // x2
  _QWORD *v12; // x3
  const __CFString *v14; // x8
  NSString *v15; // x0
  NSDictionary *v16; // x21
  _QWORD v17[3]; // [xsp+8h] [xbp-98h] BYREF
  _QWORD v18[3]; // [xsp+20h] [xbp-80h] BYREF
  _QWORD v19[3]; // [xsp+38h] [xbp-68h] BYREF
  _QWORD v20[3]; // [xsp+50h] [xbp-50h] BYREF

  if ( !-[DLWTailscaleTCPConnection useTLS](self, "useTLS", a3) )
    return objc_autoreleaseReturnValue(0);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection pinSHA256](self, "pinSHA256"));
  v5 = -[NSData length](v4, "length");
  objc_release(v4);
  if ( v5 == (NSString *)32 )
  {
    v19[0] = kCFStreamSSLPeerName;
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection expectedPeerName](self, "expectedPeerName"));
    v7 = (const __CFString *)v6;
    if ( !v6 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection host](self, "host"));
      v5 = v8;
      v7 = &stru_100735290;
      if ( v8 )
        v7 = (const __CFString *)v8;
    }
    v20[0] = v7;
    v19[1] = CFSTR("GCDAsyncSocketUseOpenSSLForTLS");
    v9 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
    v20[1] = v9;
    v19[2] = CFSTR("GCDAsyncSocketSSLPinSHA256");
    v10 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection pinSHA256](self, "pinSHA256"));
    v20[2] = v10;
    v11 = v20;
    v12 = v19;
  }
  else
  {
    v17[0] = kCFStreamSSLPeerName;
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection expectedPeerName](self, "expectedPeerName"));
    v14 = (const __CFString *)v6;
    if ( !v6 )
    {
      v15 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection host](self, "host"));
      v5 = v15;
      v14 = &stru_100735290;
      if ( v15 )
        v14 = (const __CFString *)v15;
    }
    v18[0] = v14;
    v17[1] = CFSTR("GCDAsyncSocketUseOpenSSLForTLS");
    v9 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
    v18[1] = v9;
    v17[2] = CFSTR("GCDAsyncSocketSSLAllowInsecure");
    v10 = objc_retainAutoreleasedReturnValue(
            +[NSNumber numberWithBool:](
              &OBJC_CLASS___NSNumber,
              "numberWithBool:",
              -[DLWTailscaleTCPConnection skipTLSVerification](self, "skipTLSVerification")));
    v18[2] = v10;
    v11 = v18;
    v12 = v17;
  }
  v16 = objc_retainAutoreleasedReturnValue(
          +[NSDictionary dictionaryWithObjects:forKeys:count:](
            &OBJC_CLASS___NSDictionary,
            "dictionaryWithObjects:forKeys:count:",
            v11,
            v12,
            3));
  objc_release(v10);
  objc_release(v9);
  if ( !v6 )
    objc_release(v5);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v16);
}
