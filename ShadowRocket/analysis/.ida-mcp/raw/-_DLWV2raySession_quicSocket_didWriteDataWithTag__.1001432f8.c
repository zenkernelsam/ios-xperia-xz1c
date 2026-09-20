// -[DLWV2raySession quicSocket:didWriteDataWithTag:] @ 0x1001432f8 size=0x48
void __cdecl -[DLWV2raySession quicSocket:didWriteDataWithTag:](
        DLWV2raySession *self,
        SEL a2,
        id a3,
        signed __int64 a4)
{
  DLWMuxSessionDelegate *v6; // x21

  v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate", a3));
  -[DLWMuxSessionDelegate muxSession:didWriteDataWithStreamId:](v6, "muxSession:didWriteDataWithStreamId:", self, a4);
  objc_release(v6);
}