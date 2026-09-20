// -[DLWOpenConnectSocket udpSocket:didConnectToAddress:] @ 0x10012404c
void __cdecl -[DLWOpenConnectSocket udpSocket:didConnectToAddress:](DLWOpenConnectSocket *self, SEL a2, id a3, id a4)
{
  DLWUdpSocket *v5; // x20
  DLWUdpSocket *v6; // x21

  v5 = (DLWUdpSocket *)objc_retain(a3);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket dtlsSocket](self, "dtlsSocket"));
  objc_release(v5);
  objc_release(v6);
  if ( v6 == v5 )
    -[DLWOpenConnectSocket doDTLSHandshake](self, "doDTLSHandshake");
}
