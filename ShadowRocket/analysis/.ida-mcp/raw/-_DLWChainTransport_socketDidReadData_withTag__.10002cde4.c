// -[DLWChainTransport socketDidReadData:withTag:] @ 0x10002cde4 size=0x54
void __cdecl -[DLWChainTransport socketDidReadData:withTag:](DLWChainTransport *self, SEL a2, id a3, signed __int64 a4)
{
  id v6; // x21

  v6 = objc_retain(a3);
  -[DLWChainTransport setReading:](self, "setReading:", 0);
  -[DLWChainTransport handleReadData:tag:](self, "handleReadData:tag:", v6, a4);
  objc_release(v6);
}