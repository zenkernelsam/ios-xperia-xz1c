// -[DLWChainTransport supportsHTTP2] @ 0x10002b98c
bool __cdecl -[DLWChainTransport supportsHTTP2](DLWChainTransport *self, SEL a2)
{
  id v2; // x19
  unsigned __int8 v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport socket](self, "socket"));
  v3 = (unsigned __int8)objc_msgSend(v2, "supportsHTTP2");
  objc_release(v2);
  return v3;
}
