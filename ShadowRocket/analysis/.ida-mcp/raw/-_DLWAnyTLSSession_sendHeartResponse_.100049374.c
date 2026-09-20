// -[DLWAnyTLSSession sendHeartResponse] @ 0x100049374 size=0xe4
void __cdecl -[DLWAnyTLSSession sendHeartResponse](DLWAnyTLSSession *self, SEL a2)
{
  NSMutableData *v3; // x19
  DLWChainSocket *v4; // x20
  DLWNetworkUsage *v5; // x20
  __int16 v6; // [xsp+6h] [xbp-1Ah] BYREF
  int v7; // [xsp+8h] [xbp-18h] BYREF
  char v8; // [xsp+Fh] [xbp-11h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", 7));
  v8 = 9;
  -[NSMutableData appendBytes:length:](v3, "appendBytes:length:", &v8, 1);
  v7 = 0;
  -[NSMutableData appendBytes:length:](v3, "appendBytes:length:", &v7, 4);
  v6 = 0;
  -[NSMutableData appendBytes:length:](v3, "appendBytes:length:", &v6, 2);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSSession remote](self, "remote"));
  -[DLWChainSocket writeData:withTimeout:tag:](v4, "writeData:withTimeout:tag:", v3, 0, -1.0);
  objc_release(v4);
  v5 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage proxyOutBytes:](v5, "proxyOutBytes:", -[NSMutableData length](v3, "length"));
  objc_release(v5);
  objc_release(v3);
}