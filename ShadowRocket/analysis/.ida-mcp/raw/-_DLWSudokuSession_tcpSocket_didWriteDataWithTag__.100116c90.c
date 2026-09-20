// -[DLWSudokuSession tcpSocket:didWriteDataWithTag:] @ 0x100116c90 size=0x54
void __cdecl -[DLWSudokuSession tcpSocket:didWriteDataWithTag:](
        DLWSudokuSession *self,
        SEL a2,
        id a3,
        signed __int64 a4)
{
  DLWMuxSessionDelegate *v6; // x21

  if ( a4 >= 1 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate", a3));
    -[DLWMuxSessionDelegate muxSession:didWriteDataWithStreamId:](v6, "muxSession:didWriteDataWithStreamId:", self, a4);
    objc_release(v6);
  }
}