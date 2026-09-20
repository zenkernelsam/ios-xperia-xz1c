// -[DLWTcpSocket shouldUseLwipSocketForRaw] @ 0x10015a8ec
bool __cdecl -[DLWTcpSocket shouldUseLwipSocketForRaw](DLWTcpSocket *self, SEL a2)
{
  DLWServer *v3; // x19
  DLWLowSocket *v4; // x20
  unsigned __int8 v5; // w21

  if ( -[DLWTcpSocket type](self, "type") != 3 )
    return 0;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket server](self, "server"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer lowSocket](v3, "lowSocket"));
  v5 = -[DLWLowSocket lwipRawSocketEnabled](v4, "lwipRawSocketEnabled");
  objc_release(v4);
  objc_release(v3);
  return v5;
}
