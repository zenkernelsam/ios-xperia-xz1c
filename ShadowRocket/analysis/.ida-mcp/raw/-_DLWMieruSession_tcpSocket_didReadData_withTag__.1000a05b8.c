// -[DLWMieruSession tcpSocket:didReadData:withTag:] @ 0x1000a05b8 size=0x94
void __cdecl -[DLWMieruSession tcpSocket:didReadData:withTag:](
        DLWMieruSession *self,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5)
{
  id v6; // x20
  DLWNetworkUsage *v7; // x21
  void *v8; // x21

  v6 = objc_retain(a4);
  -[DLWMieruSession setReading:](self, "setReading:", 0);
  v7 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage proxyInBytes:](v7, "proxyInBytes:", objc_msgSend(v6, "length"));
  objc_release(v7);
  v8 = objc_msgSend(v6, "length");
  objc_release(v6);
  if ( v8 )
    -[DLWMieruSession parseAvailableSegments](self, "parseAvailableSegments");
  -[DLWMieruSession continueRead](self, "continueRead");
}