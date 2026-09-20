// -[DLWMieruSession underlayConnected] @ 0x10009d18c size=0x60
bool __cdecl -[DLWMieruSession underlayConnected](DLWMieruSession *self, SEL a2)
{
  DLWDispatchUDPSocket *v3; // x0
  DLWDispatchUDPSocket *v4; // x19
  unsigned __int8 v5; // w20

  if ( -[DLWMieruSession udpTransport](self, "udpTransport") )
    v3 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession udpSocket](self, "udpSocket"));
  else
    v3 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession socket](self, "socket"));
  v4 = v3;
  v5 = -[DLWDispatchUDPSocket isConnected](v3, "isConnected");
  objc_release(v4);
  return v5;
}