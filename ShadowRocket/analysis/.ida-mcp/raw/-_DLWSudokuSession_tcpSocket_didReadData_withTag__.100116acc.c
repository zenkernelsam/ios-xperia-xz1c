// -[DLWSudokuSession tcpSocket:didReadData:withTag:] @ 0x100116acc size=0x1c4
void __cdecl -[DLWSudokuSession tcpSocket:didReadData:withTag:](
        DLWSudokuSession *self,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5)
{
  id v6; // x21
  DLWNetworkUsage *v7; // x20
  DLWSudokuBackend *v8; // x22
  id v9; // x20
  const __CFString *v10; // x2
  DLWSudokuBackend *v11; // x21
  unsigned __int8 v12; // w22
  DLWServer *v13; // x21
  DLWMuxSessionDelegate *v14; // x21
  DLWSudokuBackend *v15; // x21
  unsigned __int8 v16; // w22
  __int64 v17; // [xsp+8h] [xbp-28h] BYREF

  v6 = objc_retain(a4);
  v7 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage proxyInBytes:](v7, "proxyInBytes:", objc_msgSend(v6, "length"));
  objc_release(v7);
  v17 = 0;
  v8 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession backend](self, "backend"));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend backendReadData:state:](v8, "backendReadData:state:", v6, &v17));
  objc_release(v6);
  objc_release(v8);
  if ( (v17 & 2) != 0 )
  {
    v10 = CFSTR("sudoku backend decode failed");
LABEL_7:
    -[DLWSudokuSession closeWithReason:](self, "closeWithReason:", v10);
    goto LABEL_8;
  }
  if ( (v17 & 4) != 0 )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession backend](self, "backend"));
    v12 = -[DLWSudokuBackend backendHandshake](v11, "backendHandshake");
    objc_release(v11);
    if ( (v12 & 1) != 0 )
    {
      if ( !-[DLWMuxSession handshaked](self, "handshaked") )
      {
        -[DLWMuxSession setHandshaked:](self, "setHandshaked:", 1);
        v13 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
        -[DLWServer setFails:](v13, "setFails:", 0);
        objc_release(v13);
        -[DLWSudokuSession startKeepaliveTimer](self, "startKeepaliveTimer");
        v14 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
        -[DLWMuxSessionDelegate muxSessionDidHandshake:](v14, "muxSessionDidHandshake:", self);
        objc_release(v14);
        -[DLWSudokuSession flushPendingWrites](self, "flushPendingWrites");
      }
      goto LABEL_3;
    }
    v15 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession backend](self, "backend"));
    v16 = -[DLWSudokuBackend backendHasFailed](v15, "backendHasFailed");
    objc_release(v15);
    if ( (v16 & 1) != 0 )
    {
      v10 = CFSTR("sudoku StartMux failed");
      goto LABEL_7;
    }
  }
LABEL_3:
  if ( objc_msgSend(v9, "length") )
    -[DLWSudokuSession parseMuxData:](self, "parseMuxData:", v9);
  -[DLWSudokuSession continueRead](self, "continueRead");
LABEL_8:
  objc_release(v9);
}