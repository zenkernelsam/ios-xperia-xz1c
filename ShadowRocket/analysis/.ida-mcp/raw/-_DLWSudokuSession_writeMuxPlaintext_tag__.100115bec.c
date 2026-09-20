// -[DLWSudokuSession writeMuxPlaintext:tag:] @ 0x100115bec size=0x174
void __cdecl -[DLWSudokuSession writeMuxPlaintext:tag:](DLWSudokuSession *self, SEL a2, id a3, signed __int64 a4)
{
  id v6; // x22
  DLWSudokuBackend *v7; // x23
  DLWSudokuWritePacket *v8; // x19
  DLWChainSocket *v9; // x22
  DLWDispatchTimer *v10; // x20
  DLWNetworkUsage *v11; // x20

  v6 = objc_retain(a3);
  if ( -[DLWMuxSession handshaked](self, "handshaked") )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession backend](self, "backend"));
    v8 = (DLWSudokuWritePacket *)objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend backendWriteData:](v7, "backendWriteData:", v6));
    objc_release(v6);
    objc_release(v7);
    if ( !-[DLWSudokuWritePacket length](v8, "length") )
    {
      -[DLWSudokuSession closeWithReason:](self, "closeWithReason:", CFSTR("sudoku mux encrypt failed"));
      goto LABEL_6;
    }
    v9 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession socket](self, "socket"));
    -[DLWChainSocket writeData:withTimeout:tag:](v9, "writeData:withTimeout:tag:", v8, a4, -1.0);
    objc_release(v9);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession keepaliveTimer](self, "keepaliveTimer"));
    -[DLWDispatchTimer startAfterAdaptive:](v10, "startAfterAdaptive:", 15000000000LL);
    objc_release(v10);
    v11 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage proxyOutBytes:](v11, "proxyOutBytes:", -[DLWSudokuWritePacket length](v8, "length"));
  }
  else
  {
    v8 = -[DLWSudokuWritePacket initWithData:tag:](
           objc_alloc(&OBJC_CLASS___DLWSudokuWritePacket),
           "initWithData:tag:",
           v6,
           a4);
    objc_release(v6);
    v11 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession pendingWrites](self, "pendingWrites"));
    -[DLWNetworkUsage addObject:](v11, "addObject:", v8);
  }
  objc_release(v11);
LABEL_6:
  objc_release(v8);
}