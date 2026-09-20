// -[DLWChainTransport backendPreTlsSettings] @ 0x10002d010
// attributes: thunk
id __cdecl -[DLWChainTransport backendPreTlsSettings](DLWChainTransport *self, SEL a2)
{
  return -[DLWChainTransport targetTLSSettings](self, "targetTLSSettings");
}
