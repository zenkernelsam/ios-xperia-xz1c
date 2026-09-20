// -[DLWMuxSocket doConnectTimeout] @ 0x10004e25c
void __cdecl -[DLWMuxSocket doConnectTimeout](DLWMuxSocket *self, SEL a2)
{
  id v3; // x20

  -[DLWMuxSocket endConnectTimeout](self, "endConnectTimeout");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSocket connectTimeoutError](self, "connectTimeoutError"));
  -[DLWMuxSocket closeWithError:](self, "closeWithError:", v3);
  objc_release(v3);
}
