// -[DLWSudokuSession tcpSocket:didConnectToHost:port:] @ 0x100116a28 size=0xa4
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWSudokuSession tcpSocket:didConnectToHost:port:](
        DLWSudokuSession *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  DLWSudokuBackend *v6; // x20
  DLWSudokuBackend *v7; // x21
  unsigned int v8; // w22

  -[DLWMuxSession setConnected:](self, "setConnected:", 1, a4, a5);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession backend](self, "backend"));
  if ( -[DLWSudokuBackend backendHandshake](v6, "backendHandshake") )
  {
    objc_release(v6);
  }
  else
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession backend](self, "backend"));
    v8 = -[DLWSudokuBackend backendHasFailed](v7, "backendHasFailed");
    objc_release(v7);
    objc_release(v6);
    if ( v8 )
    {
      -[DLWSudokuSession closeWithReason:](self, "closeWithReason:", CFSTR("sudoku handshake start failed"));
      return;
    }
  }
  -[DLWSudokuSession continueRead](self, "continueRead");
}