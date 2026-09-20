// -[DLWMkcpConnection ackWithStreamId:] @ 0x10044dac0
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMkcpConnection ackWithStreamId:](DLWMkcpConnection *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x19
  DLWMkcpConnectionDelegate *v5; // x0
  DLWMkcpConnectionDelegate *v6; // x20

  v3 = *(_QWORD *)&a3;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection delegate](self, "delegate"));
  v6 = v5;
  if ( v5 )
    -[DLWMkcpConnectionDelegate mkcpConnection:didWriteDataWithStreamId:](
      v5,
      "mkcpConnection:didWriteDataWithStreamId:",
      self,
      v3);
  objc_release(v6);
}
