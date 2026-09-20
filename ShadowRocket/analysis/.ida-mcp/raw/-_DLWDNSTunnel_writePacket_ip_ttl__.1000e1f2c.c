// -[DLWDNSTunnel writePacket:ip:ttl:] @ 0x1000e1f2c size=0xac
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWDNSTunnel writePacket:ip:ttl:](DLWDNSTunnel *self, SEL a2, id a3, id a4, unsigned __int16 a5)
{
  __int64 v5; // x19
  id v8; // x22
  id v9; // x20
  void *v10; // x23
  id v11; // x19

  v5 = a5;
  v8 = objc_retain(a4);
  v9 = objc_retain(a3);
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "udpPayload"));
  v11 = objc_retainAutoreleasedReturnValue(
          -[DLWDNSTunnel recordWithData:ip:ttl:queryId:](
            self,
            "recordWithData:ip:ttl:queryId:",
            v10,
            v8,
            v5,
            0xFFFFFFFFLL));
  objc_release(v8);
  -[DLWDNSTunnel writePacket:answer:](self, "writePacket:answer:", v9, v11);
  objc_release(v9);
  objc_release(v11);
  objc_release(v10);
}