// -[DLWProxyStream mitmSession:didSendDataToClient:] @ 0x10019b06c size=0x6c
void __cdecl -[DLWProxyStream mitmSession:didSendDataToClient:](DLWProxyStream *self, SEL a2, id a3, id a4)
{
  id v5; // x20
  GCDAsyncSocket *v6; // x19

  v5 = objc_retain(a4);
  -[DLWProxyStream setPendingHTTP2ClientWriteCount:](
    self,
    "setPendingHTTP2ClientWriteCount:",
    (char *)-[DLWProxyStream pendingHTTP2ClientWriteCount](self, "pendingHTTP2ClientWriteCount") + 1);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
  -[GCDAsyncSocket writeData:withTimeout:tag:](v6, "writeData:withTimeout:tag:", v5, -15, -1.0);
  objc_release(v5);
  objc_release(v6);
}