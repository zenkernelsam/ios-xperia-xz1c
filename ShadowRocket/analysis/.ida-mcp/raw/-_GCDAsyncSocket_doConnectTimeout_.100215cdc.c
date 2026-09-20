// -[GCDAsyncSocket doConnectTimeout] @ 0x100215cdc
void __cdecl -[GCDAsyncSocket doConnectTimeout](GCDAsyncSocket *self, SEL a2)
{
  id v3; // x20

  -[GCDAsyncSocket endConnectTimeout](self, "endConnectTimeout");
  v3 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket connectTimeoutError](self, "connectTimeoutError"));
  -[GCDAsyncSocket closeWithError:](self, "closeWithError:", v3);
  objc_release(v3);
}
