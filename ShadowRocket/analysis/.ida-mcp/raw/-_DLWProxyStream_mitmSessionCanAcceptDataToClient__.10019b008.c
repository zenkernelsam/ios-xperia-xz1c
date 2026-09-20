// -[DLWProxyStream mitmSessionCanAcceptDataToClient:] @ 0x10019b008 size=0x64
bool __cdecl -[DLWProxyStream mitmSessionCanAcceptDataToClient:](DLWProxyStream *self, SEL a2, id a3)
{
  GCDAsyncSocket *v4; // x19
  bool v5; // w20

  v4 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local", a3));
  v5 = v4
    && (-[DLWBaseStream flags](self, "flags") & 0x180) == 0
    && -[DLWProxyStream pendingHTTP2ClientWriteCount](self, "pendingHTTP2ClientWriteCount") < 8;
  objc_release(v4);
  return v5;
}