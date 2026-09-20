// -[DLWDNSTunnel writeNoErrorEmptyPacket:] @ 0x1000e2288 size=0x88
void __cdecl -[DLWDNSTunnel writeNoErrorEmptyPacket:](DLWDNSTunnel *self, SEL a2, id a3)
{
  id v4; // x20
  void *v5; // x21
  id v6; // x22

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "udpPayload"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel recordWithData:ip:ttl:queryId:](self, "recordWithData:ip:ttl:queryId:", v5, 0, 60, 0xFFFFFFFFLL));
  -[DLWDNSTunnel writePacket:answer:](self, "writePacket:answer:", v4, v6);
  objc_release(v4);
  objc_release(v6);
  objc_release(v5);
}