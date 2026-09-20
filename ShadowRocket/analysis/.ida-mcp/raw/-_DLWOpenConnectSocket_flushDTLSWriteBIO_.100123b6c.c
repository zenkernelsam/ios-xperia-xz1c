// -[DLWOpenConnectSocket flushDTLSWriteBIO] @ 0x100123b6c
void __cdecl -[DLWOpenConnectSocket flushDTLSWriteBIO](DLWOpenConnectSocket *self, SEL a2)
{
  __int64 v3; // x0
  __int64 v4; // x21
  NSMutableData *v5; // x19
  int v6; // w0
  DLWUdpSocket *v7; // x20
  DLWNetworkUsage *v8; // x20

  if ( self->_dtls_wbio )
  {
    if ( self->_dtlsSocket )
    {
      v3 = sub_1002A386C();
      if ( v3 )
      {
        v4 = v3;
        v5 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", v3));
        v6 = sub_1002A2FF4(
               self->_dtls_wbio,
               -[NSMutableData mutableBytes](objc_retainAutorelease(v5), "mutableBytes"),
               v4);
        if ( v6 >= 1 )
        {
          -[NSMutableData setLength:](v5, "setLength:", (unsigned int)v6);
          v7 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket dtlsSocket](self, "dtlsSocket"));
          -[DLWUdpSocket writeData:](v7, "writeData:", v5);
          objc_release(v7);
          v8 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
          -[DLWNetworkUsage proxyOutBytes:](v8, "proxyOutBytes:", -[NSMutableData length](v5, "length"));
          objc_release(v8);
        }
        objc_release(v5);
      }
    }
  }
}
