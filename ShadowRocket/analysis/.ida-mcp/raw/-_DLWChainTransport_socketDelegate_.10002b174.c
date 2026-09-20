// -[DLWChainTransport socketDelegate] @ 0x10002b174 size=0x44
id __cdecl -[DLWChainTransport socketDelegate](DLWChainTransport *self, SEL a2)
{
  DLWChainSocket *v2; // x19
  DLWTcpSocketDelegate *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport chainSocket](self, "chainSocket"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastDelegate](v2, "lastDelegate"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}