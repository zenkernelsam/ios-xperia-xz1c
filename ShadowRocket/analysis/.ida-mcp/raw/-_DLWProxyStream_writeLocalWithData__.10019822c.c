// -[DLWProxyStream writeLocalWithData:] @ 0x10019822c
void __cdecl -[DLWProxyStream writeLocalWithData:](DLWProxyStream *self, SEL a2, id a3)
{
  id v4; // x20
  GCDAsyncSocket *v5; // x19

  v4 = objc_retain(a3);
  -[DLWScriptStream setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  -[DLWProxyStream setPendingLocalWrite:](
    self,
    "setPendingLocalWrite:",
    (char *)objc_msgSend(v4, "length") + -[DLWProxyStream pendingLocalWrite](self, "pendingLocalWrite"));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
  -[GCDAsyncSocket writeData:withTimeout:tag:](v5, "writeData:withTimeout:tag:", v4, objc_msgSend(v4, "length"), -1.0);
  objc_release(v4);
  objc_release(v5);
}
