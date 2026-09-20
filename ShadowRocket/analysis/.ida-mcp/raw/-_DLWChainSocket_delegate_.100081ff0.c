// -[DLWChainSocket delegate] @ 0x100081ff0 size=0x8c
DLWTcpSocketDelegate *__cdecl -[DLWChainSocket delegate](DLWChainSocket *self, SEL a2)
{
  DLWChainTransport *v3; // x19
  DLWTcpSocketDelegate *v4; // x20
  DLWTcpSocket *v5; // x21

  v3 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
  if ( -[DLWChainTransport isActive](v3, "isActive") )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastDelegate](self, "lastDelegate"));
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegate](v5, "delegate"));
    objc_release(v5);
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}