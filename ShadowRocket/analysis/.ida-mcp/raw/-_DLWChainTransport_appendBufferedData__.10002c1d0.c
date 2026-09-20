// -[DLWChainTransport appendBufferedData:] @ 0x10002c1d0
void __cdecl -[DLWChainTransport appendBufferedData:](DLWChainTransport *self, SEL a2, id a3)
{
  id v5; // x0
  id v6; // x19
  void *v7; // x21
  void *v8; // x22

  v5 = objc_retainAutorelease(a3);
  v6 = objc_retain(a3);
  v7 = objc_msgSend(v6, "bytes");
  v8 = objc_msgSend(v6, "length");
  objc_release(v6);
  -[DLWChainTransport appendBufferedBytes:length:](self, "appendBufferedBytes:length:", v7, v8);
}
