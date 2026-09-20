// -[DLWProxyStream socks5RelayWithRequest:] @ 0x100199494
void __cdecl -[DLWProxyStream socks5RelayWithRequest:](DLWProxyStream *self, SEL a2, id a3)
{
  GCDAsyncUdpSocket *v4; // x20
  OS_dispatch_queue *v5; // x21
  OS_dispatch_queue *v6; // x22
  GCDAsyncUdpSocket *v7; // x20
  GCDAsyncSocket *v8; // x21
  NSData *v9; // x23
  _BYTE *v10; // x22
  __int64 v11; // x2
  NSMutableData *v12; // x21
  int v13; // w8
  __int64 v14; // x8
  __int64 v15; // x3
  GCDAsyncSocket *v16; // x19
  __int16 v17; // [xsp+Eh] [xbp-32h] BYREF

  v4 = objc_alloc(&OBJC_CLASS___GCDAsyncUdpSocket);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](self, "queue"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](self, "queue"));
  v7 = -[GCDAsyncUdpSocket initWithDelegate:delegateQueue:socketQueue:](
         v4,
         "initWithDelegate:delegateQueue:socketQueue:",
         self,
         v5,
         v6);
  objc_release(v6);
  objc_release(v5);
  -[DLWProxyStream setUdpSocket:](self, "setUdpSocket:", v7);
  -[GCDAsyncUdpSocket setMaxReceiveIPv4BufferSize:](v7, "setMaxReceiveIPv4BufferSize:", 1500);
  -[GCDAsyncUdpSocket setMaxReceiveIPv6BufferSize:](v7, "setMaxReceiveIPv6BufferSize:", 1500);
  -[GCDAsyncUdpSocket bindToPort:interface:error:](v7, "bindToPort:interface:error:", 0, 0, 0);
  -[GCDAsyncUdpSocket receiveOnce:](v7, "receiveOnce:", 0);
  v17 = __rev16(-[GCDAsyncUdpSocket localPort](v7, "localPort"));
  v8 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
  v9 = objc_retainAutoreleasedReturnValue(-[GCDAsyncSocket localAddress](v8, "localAddress"));
  v10 = -[NSData bytes](objc_retainAutorelease(v9), "bytes");
  objc_release(v9);
  objc_release(v8);
  if ( v10[1] == 2 )
    v11 = 10;
  else
    v11 = 22;
  v12 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", v11));
  -[NSMutableData appendBytes:length:](v12, "appendBytes:length:", &unk_10055FE68, 3);
  v13 = (unsigned __int8)v10[1];
  if ( v13 == 30 )
  {
    -[NSMutableData appendBytes:length:](v12, "appendBytes:length:", "\x04", 4);
    v15 = 16;
    v14 = 8;
    goto LABEL_8;
  }
  if ( v13 == 2 )
  {
    -[NSMutableData appendBytes:length:](v12, "appendBytes:length:", "\x01", 1);
    v14 = 4;
    v15 = 4;
LABEL_8:
    -[NSMutableData appendBytes:length:](v12, "appendBytes:length:", &v10[v14], v15);
    -[NSMutableData appendBytes:length:](v12, "appendBytes:length:", &v17, 2);
  }
  v16 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream local](self, "local"));
  -[GCDAsyncSocket writeData:withTimeout:tag:](v16, "writeData:withTimeout:tag:", v12, -2, -1.0);
  objc_release(v16);
  objc_release(v12);
  objc_release(v7);
}
