// -[DLWChainTransport completeCurrentReadWithResult:] @ 0x10002c840
void __cdecl -[DLWChainTransport completeCurrentReadWithResult:](DLWChainTransport *self, SEL a2, id a3)
{
  id v4; // x19
  GCDAsyncReadPacket *v5; // x0
  GCDAsyncReadPacket *v6; // x20
  signed __int64 tag; // x22
  id v8; // x23
  id v9; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport currentRead](self, "currentRead"));
  v6 = v5;
  if ( v5 )
  {
    tag = v5->tag;
    -[DLWChainTransport setCurrentRead:](self, "setCurrentRead:", 0);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport socketDelegate](self, "socketDelegate"));
    if ( (objc_opt_respondsToSelector(v8, "tcpSocket:didReadData:withTag:") & 1) != 0 )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport callbackTcpSocket](self, "callbackTcpSocket"));
      objc_msgSend(v8, "tcpSocket:didReadData:withTag:", v9, v4, tag);
      objc_release(v9);
    }
    objc_release(v8);
  }
  objc_release(v6);
  objc_release(v4);
}
