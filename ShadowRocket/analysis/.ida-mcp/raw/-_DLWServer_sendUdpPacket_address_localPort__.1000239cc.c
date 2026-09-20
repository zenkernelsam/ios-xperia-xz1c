// -[DLWServer sendUdpPacket:address:localPort:] @ 0x1000239cc
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWServer sendUdpPacket:address:localPort:](DLWServer *self, SEL a2, id a3, id a4, unsigned __int16 a5)
{
  __int64 v5; // x19
  id v8; // x22
  id v9; // x20
  DLWLowSocket *v10; // x21

  v5 = a5;
  v8 = objc_retain(a4);
  v9 = objc_retain(a3);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWServer lowSocket](self, "lowSocket"));
  -[DLWLowSocket sendUdpPacket:address:localPort:](v10, "sendUdpPacket:address:localPort:", v9, v8, v5);
  objc_release(v8);
  objc_release(v9);
  objc_release(v10);
}
