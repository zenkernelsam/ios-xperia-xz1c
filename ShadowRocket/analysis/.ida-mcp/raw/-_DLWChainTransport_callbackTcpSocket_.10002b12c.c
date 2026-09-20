// -[DLWChainTransport callbackTcpSocket] @ 0x10002b12c size=0x4
// attributes: thunk
id __cdecl -[DLWChainTransport callbackTcpSocket](DLWChainTransport *self, SEL a2)
{
  return -[DLWChainTransport chainSocket](self, "chainSocket");
}