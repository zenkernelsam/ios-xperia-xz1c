// -[DLWRelaySocket writePacket:host:port:isDomain:] @ 0x1000b24ec
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWRelaySocket writePacket:host:port:isDomain:](
        DLWRelaySocket *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5,
        bool a6)
{
  __int64 v6; // x19
  id v9; // x22
  void *v10; // x20

  v6 = a5;
  v9 = objc_retain(a4);
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "udpPayload"));
  -[DLWRelaySocket writePayload:host:port:](self, "writePayload:host:port:", v10, v9, v6);
  objc_release(v9);
  objc_release(v10);
}
