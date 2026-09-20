// -[DLWChainSocket delegateQueue] @ 0x100082100 size=0x44
OS_dispatch_queue *__cdecl -[DLWChainSocket delegateQueue](DLWChainSocket *self, SEL a2)
{
  DLWTcpSocket *v2; // x19
  OS_dispatch_queue *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegateQueue](v2, "delegateQueue"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}