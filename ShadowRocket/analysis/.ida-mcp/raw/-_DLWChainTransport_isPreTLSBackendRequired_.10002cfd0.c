// -[DLWChainTransport isPreTLSBackendRequired] @ 0x10002cfd0
bool __cdecl -[DLWChainTransport isPreTLSBackendRequired](DLWChainTransport *self, SEL a2)
{
  NSDictionary *v2; // x19
  bool v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport targetTLSSettings](self, "targetTLSSettings"));
  v3 = -[NSDictionary count](v2, "count") != 0;
  objc_release(v2);
  return v3;
}
