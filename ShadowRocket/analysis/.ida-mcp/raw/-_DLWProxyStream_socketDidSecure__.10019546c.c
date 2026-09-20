// -[DLWProxyStream socketDidSecure:] @ 0x10019546c
void __cdecl -[DLWProxyStream socketDidSecure:](DLWProxyStream *self, SEL a2, id a3)
{
  GCDAsyncSocket *v4; // x20
  GCDAsyncSocket *v5; // x21
  DLWHTTPParser *v6; // x20

  v4 = (GCDAsyncSocket *)objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
  objc_release(v4);
  objc_release(v5);
  if ( v5 == v4 )
  {
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xDFFFFFF9);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
    -[DLWHTTPParser setType:](v6, "setType:", 1);
    objc_release(v6);
    -[DLWProxyStream readLocalDataWithTag:maxLength:](self, "readLocalDataWithTag:maxLength:", -9, 0);
  }
}
