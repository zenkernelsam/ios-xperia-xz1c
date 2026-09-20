// -[DLWL3UdpRelaySocket connectToAddress:] @ 0x1000b3604 size=0xfc
void __cdecl -[DLWL3UdpRelaySocket connectToAddress:](DLWL3UdpRelaySocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLogger *v5; // x21
  NSString *v6; // x22
  DLWServer *v7; // x21
  DLWUDPTunnelSession *v8; // x0
  DLWUDPTunnelSession *session; // x8

  v4 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket socketId](self, "socketId"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("relay socket <%@> => connect address => %@"), v6, v4);
    objc_release(v6);
    objc_release(v5);
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
  v8 = (DLWUDPTunnelSession *)objc_retainAutoreleasedReturnValue(-[DLWServer sessionWithDelegate:address:](v7, "sessionWithDelegate:address:", self, v4));
  session = self->_session;
  self->_session = v8;
  objc_release(session);
  objc_release(v7);
  -[DLWRelaySocket notifyDelegateDidConnectToAddress:async:](self, "notifyDelegateDidConnectToAddress:async:", v4, 0);
  objc_release(v4);
}