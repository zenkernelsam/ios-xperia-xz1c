// -[DLWOpenConnectSocket generateConnectRequest] @ 0x100120a7c
id __cdecl -[DLWOpenConnectSocket generateConnectRequest](DLWOpenConnectSocket *self, SEL a2)
{
  NSData *v3; // x20
  NSMutableData *v4; // x20
  NSData *v5; // x21
  unsigned __int8 *v6; // x20
  __int64 i; // x8
  unsigned int v8; // t1
  _BYTE *v9; // x13
  DLWServer *v10; // x21
  __CFString *v11; // x0
  __CFString *v12; // x22
  __CFString *v13; // x20
  id v14; // x21
  NSMutableString *v15; // x19
  _BYTE v17[97]; // [xsp+17h] [xbp-89h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket dtlsMasterSecret](self, "dtlsMasterSecret"));
  objc_release(v3);
  if ( !v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", 48));
    SecRandomCopyBytes(
      kSecRandomDefault,
      0x30u,
      -[NSMutableData mutableBytes](objc_retainAutorelease(v4), "mutableBytes"));
    -[DLWOpenConnectSocket setDtlsMasterSecret:](self, "setDtlsMasterSecret:", v4);
    objc_release(v4);
  }
  v5 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket dtlsMasterSecret](self, "dtlsMasterSecret"));
  v6 = -[NSData bytes](objc_retainAutorelease(v5), "bytes");
  objc_release(v5);
  for ( i = 0; i != 96; i += 2 )
  {
    v8 = *v6++;
    v9 = &v17[i];
    *v9 = a0123456789abcd_6[(unsigned __int64)v8 >> 4];
    v9[1] = a0123456789abcd_6[v8 & 0xF];
  }
  v17[96] = 0;
  v10 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v11 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v10, "host"));
  v12 = v11;
  if ( !v11 )
    v11 = &stru_100735290;
  v13 = objc_retain(v11);
  objc_release(v12);
  objc_release(v10);
  v14 = objc_retainAutoreleasedReturnValue(
          -[DLWOpenConnectSocket cookieHeaderValueIncludingSessionToken:](
            self,
            "cookieHeaderValueIncludingSessionToken:",
            1));
  v15 = objc_retainAutoreleasedReturnValue(+[NSMutableString stringWithCapacity:](&OBJC_CLASS___NSMutableString, "stringWithCapacity:", 1024));
  -[NSMutableString appendFormat:](
    v15,
    "appendFormat:",
    CFSTR("CONNECT %@ HTTP/1.1\r\nHost: %@\r\nUser-Agent: AnyConnect Apple 4.10.06079\r\n"),
    CFSTR("/CSCOSSLC/tunnel"),
    v13);
  if ( objc_msgSend(v14, "length") )
    -[NSMutableString appendFormat:](v15, "appendFormat:", CFSTR("Cookie: %@\r\n"), v14);
  -[NSMutableString appendFormat:](
    v15,
    "appendFormat:",
    CFSTR("X-CSTP-Version: 1\r\nX-Transcend-Version: 1\r\nX-CSTP-Hostname: %@\r\nX-CSTP-Address-Type: IPv4\r\nX-CSTP-MTU: 1399\r\nX-CSTP-Base-MTU: 1399\r\nX-DTLS-Master-Secret: %s\r\nX-DTLS12-CipherSuite: ECDHE-ECDSA-AES256-GCM-SHA384:ECDHE-RSA-AES256-GCM-SHA384:ECDHE-ECDSA-AES128-GCM-SHA256:ECDHE-RSA-AES128-GCM-SHA256:AES128-GCM-SHA256\r\n\r\n"),
    v13,
    v17);
  objc_release(v14);
  objc_release(v13);
  return objc_autoreleaseReturnValue(v15);
}
