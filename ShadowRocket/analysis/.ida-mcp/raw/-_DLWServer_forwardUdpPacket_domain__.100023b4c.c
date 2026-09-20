// -[DLWServer forwardUdpPacket:domain:] @ 0x100023b4c
void __cdecl -[DLWServer forwardUdpPacket:domain:](DLWServer *self, SEL a2, id a3, id a4)
{
  id v6; // x21
  id v7; // x19
  DLWLowSocket *v8; // x20

  v6 = objc_retain(a4);
  v7 = objc_retain(a3);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWServer lowSocket](self, "lowSocket"));
  -[DLWLowSocket forwardUdpPacket:domain:](v8, "forwardUdpPacket:domain:", v7, v6);
  objc_release(v6);
  objc_release(v7);
  objc_release(v8);
}
