// -[DLWDNSTunnel fallbackTransportsForQuery:socket:] @ 0x1000e3b88 size=0xb0
bool __cdecl -[DLWDNSTunnel fallbackTransportsForQuery:socket:](DLWDNSTunnel *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  void *v8; // x23
  unsigned int v9; // w22

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_msgSend(v6, "upstreamOtherId");
  v9 = -[DLWDNSTunnel fallbackTransportForQuery:queryId:socket:](
         self,
         "fallbackTransportForQuery:queryId:socket:",
         v6,
         objc_msgSend(v6, "queryId"),
         v7);
  if ( (_DWORD)v8 != (unsigned int)objc_msgSend(v6, "queryId") )
    v9 |= -[DLWDNSTunnel fallbackTransportForQuery:queryId:socket:](
            self,
            "fallbackTransportForQuery:queryId:socket:",
            v6,
            v8,
            v7);
  objc_release(v7);
  objc_release(v6);
  return v9;
}