// -[DLWTcpSocket delegateQueue] @ 0x10015ace0
// attributes: thunk
OS_dispatch_queue *__cdecl -[DLWTcpSocket delegateQueue](DLWTcpSocket *self, SEL a2)
{
  return -[DLWTcpSocket localDelegateQueue](self, "localDelegateQueue");
}
