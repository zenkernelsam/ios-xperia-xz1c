// -[DLWGostSession parseMuxBuffer:length:] @ 0x10014f2a0 size=0x328
void __cdecl -[DLWGostSession parseMuxBuffer:length:](
        DLWGostSession *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4)
{
  unsigned __int64 v4; // x19
  __int64 v7; // x22
  int v8; // w0
  unsigned __int64 v9; // x22
  NSData *v10; // x23
  DLWMuxSessionDelegate *v11; // x24
  DLWChainSocket *v12; // x22
  DLWGostSession *v13; // x0
  __int64 v14; // x2
  DLWMuxSessionDelegate *v15; // x22

  if ( a4 )
  {
    v4 = a4;
    do
    {
      v7 = *(unsigned __int8 *)a3;
      v8 = -[DLWGostSession state](self, "state");
      if ( v8 <= 3 )
      {
        if ( v8 > 1 )
        {
          if ( v8 == 2 )
          {
            -[DLWGostSession setChunkLength:](self, "setChunkLength:", v7);
            v13 = self;
            v14 = 3;
          }
          else
          {
            -[DLWGostSession setChunkLength:](
              self,
              "setChunkLength:",
              -[DLWGostSession chunkLength](self, "chunkLength") | (v7 << 8));
            v13 = self;
            v14 = 4;
          }
          goto LABEL_29;
        }
        if ( !v8 )
        {
          v13 = self;
          v14 = 1;
          goto LABEL_29;
        }
        if ( v8 == 1 )
        {
          -[DLWGostSession setState:](self, "setState:", 2);
          -[DLWGostSession setCommand:](self, "setCommand:", v7);
          if ( (unsigned int)-[DLWGostSession command](self, "command") < 5 )
            goto LABEL_30;
          v12 = objc_retainAutoreleasedReturnValue(-[DLWGostSession socket](self, "socket"));
          -[DLWChainSocket disconnect](v12, "disconnect");
          objc_release(v12);
        }
      }
      else
      {
        if ( v8 <= 5 )
        {
          if ( v8 == 4 )
          {
            -[DLWMuxSession setStreamId:](self, "setStreamId:", v7);
            v13 = self;
            v14 = 5;
          }
          else
          {
            -[DLWMuxSession setStreamId:](
              self,
              "setStreamId:",
              -[DLWMuxSession streamId](self, "streamId") | ((_DWORD)v7 << 8));
            v13 = self;
            v14 = 6;
          }
LABEL_29:
          -[DLWGostSession setState:](v13, "setState:", v14);
          goto LABEL_30;
        }
        switch ( v8 )
        {
          case 6:
            -[DLWMuxSession setStreamId:](
              self,
              "setStreamId:",
              -[DLWMuxSession streamId](self, "streamId") | ((_DWORD)v7 << 16));
            v13 = self;
            v14 = 7;
            goto LABEL_29;
          case 7:
            -[DLWMuxSession setStreamId:](
              self,
              "setStreamId:",
              -[DLWMuxSession streamId](self, "streamId") | ((_DWORD)v7 << 24));
            if ( -[DLWGostSession chunkLength](self, "chunkLength") )
            {
              v13 = self;
              v14 = 8;
              goto LABEL_29;
            }
            -[DLWGostSession setState:](self, "setState:", 0);
            if ( -[DLWGostSession command](self, "command") == 1 )
            {
              v15 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
              -[DLWMuxSessionDelegate muxSession:didDisconnectWithStreamId:](
                v15,
                "muxSession:didDisconnectWithStreamId:",
                self,
                -[DLWMuxSession streamId](self, "streamId"));
              objc_release(v15);
            }
LABEL_30:
            ++a3;
            --v4;
            break;
          case 8:
            v9 = v4;
            if ( v4 <= -[DLWGostSession chunkLength](self, "chunkLength")
              || (v9 = -[DLWGostSession chunkLength](self, "chunkLength")) != 0 )
            {
              v10 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", a3, v9));
              v11 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
              -[DLWMuxSessionDelegate muxSession:didReadData:withStreamId:](
                v11,
                "muxSession:didReadData:withStreamId:",
                self,
                v10,
                -[DLWMuxSession streamId](self, "streamId"));
              objc_release(v11);
              goto LABEL_11;
            }
            if ( -[DLWGostSession command](self, "command") == 1 )
            {
              v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
              -[NSData muxSession:didDisconnectWithStreamId:](
                v10,
                "muxSession:didDisconnectWithStreamId:",
                self,
                -[DLWMuxSession streamId](self, "streamId"));
              v9 = 0;
LABEL_11:
              objc_release(v10);
            }
            else
            {
              v9 = 0;
            }
            a3 += v9;
            v4 -= v9;
            -[DLWGostSession setChunkLength:](
              self,
              "setChunkLength:",
              (char *)-[DLWGostSession chunkLength](self, "chunkLength") - v9);
            if ( !-[DLWGostSession chunkLength](self, "chunkLength") )
              -[DLWGostSession setState:](self, "setState:", 0);
            break;
        }
      }
    }
    while ( v4 );
  }
}