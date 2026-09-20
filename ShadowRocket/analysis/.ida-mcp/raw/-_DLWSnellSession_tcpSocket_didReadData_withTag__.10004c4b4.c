// -[DLWSnellSession tcpSocket:didReadData:withTag:] @ 0x10004c4b4 size=0x218
void __cdecl -[DLWSnellSession tcpSocket:didReadData:withTag:](
        DLWSnellSession *self,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5)
{
  id v8; // x19
  id v9; // x24
  DLWNetworkUsage *v10; // x22
  DLWSnellBackend *v11; // x23
  id v12; // x22
  NSMutableIndexSet *v13; // x24
  void *v14; // x23
  DLWMuxSessionDelegate *v15; // x24
  DLWSnellBackend *v16; // x24
  unsigned int v17; // w25
  unsigned int flags; // w25
  DLWSnellBackend *v19; // x24
  DLWMuxSessionDelegate *v20; // x0
  DLWMuxSessionDelegate *v21; // x24
  __int64 v22; // [xsp+8h] [xbp-48h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage proxyInBytes:](v10, "proxyInBytes:", objc_msgSend(v9, "length"));
  objc_release(v10);
  v22 = 0;
  v11 = objc_retainAutoreleasedReturnValue(-[DLWSnellSession backend](self, "backend"));
  v12 = objc_retainAutoreleasedReturnValue(-[DLWSnellBackend backendReadData:state:](v11, "backendReadData:state:", v9, &v22));
  objc_release(v9);
  objc_release(v11);
  if ( (v22 & 2) != 0 )
  {
    -[DLWSnellSession failWithReason:](self, "failWithReason:", CFSTR("decrypt failed"));
  }
  else
  {
    v13 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession streamIds](self, "streamIds"));
    v14 = -[NSMutableIndexSet firstIndex](v13, "firstIndex");
    objc_release(v13);
    if ( objc_msgSend(v12, "length") && (_DWORD)v14 != -1 )
    {
      v15 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
      -[DLWMuxSessionDelegate muxSession:didReadData:withStreamId:](
        v15,
        "muxSession:didReadData:withStreamId:",
        self,
        v12,
        v14);
      objc_release(v15);
    }
    v16 = objc_retainAutoreleasedReturnValue(-[DLWSnellSession backend](self, "backend"));
    v17 = -[DLWSnellBackend receivedFinal](v16, "receivedFinal");
    objc_release(v16);
    if ( v17 && (_DWORD)v14 != -1 )
    {
      flags = self->flags;
      self->flags = flags & 0xFFFFFFFE;
      v19 = objc_retainAutoreleasedReturnValue(-[DLWSnellSession backend](self, "backend"));
      -[DLWSnellBackend resetFinal](v19, "resetFinal");
      objc_release(v19);
      v20 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
      v21 = v20;
      if ( (flags & 1) != 0 )
        -[DLWMuxSessionDelegate muxSession:didFinishClosingStreamId:](
          v20,
          "muxSession:didFinishClosingStreamId:",
          self,
          v14);
      else
        -[DLWMuxSessionDelegate muxSession:didDisconnectWithStreamId:](
          v20,
          "muxSession:didDisconnectWithStreamId:",
          self,
          v14);
      objc_release(v21);
    }
    objc_msgSend(v8, "readDataWithTimeout:buffer:bufferOffset:maxLength:tag:", 0, 0, 4096, a5 + 1, -1.0);
  }
  objc_release(v12);
  objc_release(v8);
}