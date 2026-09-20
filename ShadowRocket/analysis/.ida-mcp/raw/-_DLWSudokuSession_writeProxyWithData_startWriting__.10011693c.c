// -[DLWSudokuSession writeProxyWithData:startWriting:] @ 0x10011693c size=0xa8
void __cdecl -[DLWSudokuSession writeProxyWithData:startWriting:](DLWSudokuSession *self, SEL a2, id a3, bool a4)
{
  id v5; // x19
  DLWChainSocket *v6; // x20
  DLWNetworkUsage *v7; // x20

  v5 = objc_retain(a3);
  if ( objc_msgSend(v5, "length") )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession socket](self, "socket"));
    -[DLWChainSocket writeData:withTimeout:tag:](v6, "writeData:withTimeout:tag:", v5, 0, -1.0);
    objc_release(v6);
    v7 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage proxyOutBytes:](v7, "proxyOutBytes:", objc_msgSend(v5, "length"));
    objc_release(v7);
  }
  else
  {
    -[DLWSudokuSession closeWithReason:](self, "closeWithReason:", CFSTR("sudoku backend produced empty handshake"));
  }
  objc_release(v5);
}