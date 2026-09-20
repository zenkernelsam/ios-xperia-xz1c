// -[DLWMieruSession writeNextTrafficPatternWireFragment] @ 0x10009ccd4 size=0x14c
void __cdecl -[DLWMieruSession writeNextTrafficPatternWireFragment](DLWMieruSession *self, SEL a2)
{
  NSData *v3; // x19
  unsigned __int64 v4; // x21
  unsigned __int64 v5; // x22
  NSData *v6; // x21
  DLWChainSocket *v7; // x22
  DLWNetworkUsage *v8; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession trafficPatternPendingWire](self, "trafficPatternPendingWire"));
  if ( !-[DLWMieruSession closed](self, "closed") )
  {
    if ( -[NSData length](v3, "length") )
    {
      v4 = -[DLWMieruSession trafficPatternPendingOffset](self, "trafficPatternPendingOffset");
      if ( v4 < -[NSData length](v3, "length") )
      {
        v5 = -[DLWMieruSession nextTrafficPatternWireFragmentLengthForWireLength:remainingLength:](
               self,
               "nextTrafficPatternWireFragmentLengthForWireLength:remainingLength:",
               -[NSData length](v3, "length"),
               (_BYTE *)-[NSData length](v3, "length")
             - (_BYTE *)-[DLWMieruSession trafficPatternPendingOffset](self, "trafficPatternPendingOffset"));
        v6 = objc_retainAutoreleasedReturnValue(
               -[NSData subdataWithRange:](
                 v3,
                 "subdataWithRange:",
                 -[DLWMieruSession trafficPatternPendingOffset](self, "trafficPatternPendingOffset"),
                 v5));
        -[DLWMieruSession setTrafficPatternPendingOffset:](
          self,
          "setTrafficPatternPendingOffset:",
          (char *)-[DLWMieruSession trafficPatternPendingOffset](self, "trafficPatternPendingOffset") + v5);
        v7 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession socket](self, "socket"));
        -[DLWChainSocket writeData:withTimeout:tag:](
          v7,
          "writeData:withTimeout:tag:",
          v6,
          -[DLWMieruSession trafficPatternPendingStreamId](self, "trafficPatternPendingStreamId"),
          -1.0);
        objc_release(v7);
        v8 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
        -[DLWNetworkUsage proxyOutBytes:](v8, "proxyOutBytes:", -[NSData length](v6, "length"));
        objc_release(v8);
        objc_release(v6);
      }
    }
  }
  objc_release(v3);
}