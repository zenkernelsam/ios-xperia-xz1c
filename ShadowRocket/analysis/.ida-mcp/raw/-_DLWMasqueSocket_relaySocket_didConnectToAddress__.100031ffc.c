// -[DLWMasqueSocket relaySocket:didConnectToAddress:] @ 0x100031ffc
void __cdecl -[DLWMasqueSocket relaySocket:didConnectToAddress:](DLWMasqueSocket *self, SEL a2, id a3, id a4)
{
  DLWRelaySocket *v6; // x19
  id v7; // x20
  id v8; // x22
  id v9; // x23
  DLWLogger *v10; // x24
  NSString *v11; // x25
  id v12; // x26

  v6 = (DLWRelaySocket *)objc_retain(a3);
  v7 = objc_retain(a4);
  if ( self->_relaySocket == v6 && (id)-[DLWMasqueSocket sessionState](self, "sessionState") != (id)3 )
  {
    v8 = objc_retainAutoreleasedReturnValue(
           -[DLWMasqueSocket localAddressForMasquePathWithRelaySocket:address:](
             self,
             "localAddressForMasquePathWithRelaySocket:address:",
             v6,
             v7));
    v9 = objc_retainAutoreleasedReturnValue(
           -[DLWMasqueSocket remoteAddressForMasquePathWithRelaySocket:address:](
             self,
             "remoteAddressForMasquePathWithRelaySocket:address:",
             v6,
             v7));
    if ( byte_100804E10 == 1 )
    {
      v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v11 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
      v12 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket destination](v6, "destination"));
      -[DLWLogger log:format:](v10, "log:format:", 2, CFSTR("masque <%@> relay connected => %@"), v11, v12);
      objc_release(v12);
      objc_release(v11);
      objc_release(v10);
    }
    -[DLWMasqueSocket startMasqueSessionWithLocalAddress:remoteAddress:](
      self,
      "startMasqueSessionWithLocalAddress:remoteAddress:",
      v8,
      v9);
    objc_release(v9);
    objc_release(v8);
  }
  objc_release(v7);
  objc_release(v6);
}
