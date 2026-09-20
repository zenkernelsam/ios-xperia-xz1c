// -[DLWProxyStream socketDidDisconnect:withError:] @ 0x100195a74
void __cdecl -[DLWProxyStream socketDidDisconnect:withError:](DLWProxyStream *self, SEL a2, id a3, id a4)
{
  GCDAsyncSocket *v5; // x20
  GCDAsyncSocket *v6; // x21
  GCDAsyncSocket *v7; // x20

  v5 = (GCDAsyncSocket *)objc_retain(a3);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
  objc_release(v5);
  objc_release(v6);
  if ( v6 == v5 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
    -[GCDAsyncSocket setDelegate:](v7, "setDelegate:", 0);
    objc_release(v7);
    -[DLWProxyStream setLocal:](self, "setLocal:", 0);
    -[DLWProxyStream close](self, "close");
  }
}
