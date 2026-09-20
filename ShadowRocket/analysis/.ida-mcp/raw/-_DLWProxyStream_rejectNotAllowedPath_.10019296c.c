// -[DLWProxyStream rejectNotAllowedPath] @ 0x10019296c
void __cdecl -[DLWProxyStream rejectNotAllowedPath](DLWProxyStream *self, SEL a2)
{
  id v3; // x20
  GCDAsyncSocket *v4; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream rejectNotAllowedData](self, "rejectNotAllowedData"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
  -[GCDAsyncSocket writeData:withTimeout:tag:](v4, "writeData:withTimeout:tag:", v3, -18, -1.0);
  objc_release(v4);
  objc_release(v3);
}
