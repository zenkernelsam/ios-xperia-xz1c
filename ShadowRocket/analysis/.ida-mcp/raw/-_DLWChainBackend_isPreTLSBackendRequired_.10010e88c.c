// -[DLWChainBackend isPreTLSBackendRequired] @ 0x10010e88c size=0x3c
bool __cdecl -[DLWChainBackend isPreTLSBackendRequired](DLWChainBackend *self, SEL a2)
{
  DLWBackendDelegate *v2; // x19
  unsigned __int8 v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
  v3 = (unsigned __int8)-[DLWBackendDelegate isPreTLSBackendRequired](v2, "isPreTLSBackendRequired");
  objc_release(v2);
  return v3;
}