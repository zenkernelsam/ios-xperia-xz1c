// -[DLWChainTransport socket] @ 0x10002b130 size=0x44
id __cdecl -[DLWChainTransport socket](DLWChainTransport *self, SEL a2)
{
  DLWChainSocket *v2; // x19
  DLWTcpSocket *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport chainSocket](self, "chainSocket"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](v2, "socket"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}