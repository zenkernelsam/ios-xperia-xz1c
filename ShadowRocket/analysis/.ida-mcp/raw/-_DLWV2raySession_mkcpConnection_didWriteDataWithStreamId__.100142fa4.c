// -[DLWV2raySession mkcpConnection:didWriteDataWithStreamId:] @ 0x100142fa4 size=0x48
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWV2raySession mkcpConnection:didWriteDataWithStreamId:](
        DLWV2raySession *self,
        SEL a2,
        id a3,
        unsigned int a4)
{
  __int64 v4; // x19
  DLWMuxSessionDelegate *v6; // x21

  v4 = *(_QWORD *)&a4;
  v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate", a3));
  -[DLWMuxSessionDelegate muxSession:didWriteDataWithStreamId:](v6, "muxSession:didWriteDataWithStreamId:", self, v4);
  objc_release(v6);
}