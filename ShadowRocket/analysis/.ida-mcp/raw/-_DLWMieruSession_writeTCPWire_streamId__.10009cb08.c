// -[DLWMieruSession writeTCPWire:streamId:] @ 0x10009cb08 size=0xe4
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMieruSession writeTCPWire:streamId:](DLWMieruSession *self, SEL a2, id a3, unsigned int a4)
{
  __int64 v4; // x21
  id v6; // x19
  DLWChainSocket *v7; // x20
  DLWNetworkUsage *v8; // x20

  v4 = *(_QWORD *)&a4;
  v6 = objc_retain(a3);
  if ( -[DLWMieruSession shouldFragmentTCPWire:](self, "shouldFragmentTCPWire:", v6) )
  {
    -[DLWMieruSession setTrafficPatternPendingWire:](self, "setTrafficPatternPendingWire:", v6);
    -[DLWMieruSession setTrafficPatternPendingOffset:](self, "setTrafficPatternPendingOffset:", 0);
    -[DLWMieruSession setTrafficPatternPendingStreamId:](self, "setTrafficPatternPendingStreamId:", v4);
    -[DLWMieruSession setTrafficPatternPendingCompletionDelayed:](self, "setTrafficPatternPendingCompletionDelayed:", 0);
    -[DLWMieruSession writeNextTrafficPatternWireFragment](self, "writeNextTrafficPatternWireFragment");
  }
  else
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession socket](self, "socket"));
    -[DLWChainSocket writeData:withTimeout:tag:](v7, "writeData:withTimeout:tag:", v6, (unsigned int)v4, -1.0);
    objc_release(v7);
    v8 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage proxyOutBytes:](v8, "proxyOutBytes:", objc_msgSend(v6, "length"));
    objc_release(v8);
  }
  objc_release(v6);
}