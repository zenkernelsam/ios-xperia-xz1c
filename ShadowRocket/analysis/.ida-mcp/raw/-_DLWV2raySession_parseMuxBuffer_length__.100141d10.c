// -[DLWV2raySession parseMuxBuffer:length:] @ 0x100141d10 size=0x5a8
void __cdecl -[DLWV2raySession parseMuxBuffer:length:](DLWV2raySession *self, SEL a2, char *a3, unsigned __int64 a4)
{
  unsigned __int64 v4; // x20
  __int64 v7; // x22
  DLWV2raySession *v8; // x0
  __int64 v9; // x2
  __int64 v10; // x2
  DLWMuxSessionDelegate *v11; // x22
  unsigned __int64 v12; // x22
  unsigned int v13; // w0
  unsigned int v14; // w24
  NSMutableData *v15; // x0
  NSMutableData *v16; // x23
  NSMutableData *v17; // x23
  NSMutableData *v18; // x23
  __int64 v19; // x2
  NSMutableData *v20; // x23
  DLWMuxSessionDelegate *v21; // x24
  NSString *v22; // x0
  NSString *v23; // x20

  if ( !a4 )
    return;
  v4 = a4;
  while ( 2 )
  {
    v7 = (unsigned __int8)*a3;
    switch ( -[DLWV2raySession state](self, "state") )
    {
      case 0u:
        -[DLWV2raySession setNetwork:](self, "setNetwork:", 1);
        -[DLWV2raySession setMetaLength:](self, "setMetaLength:", (unsigned int)((_DWORD)v7 << 8));
        v8 = self;
        v9 = 1;
        goto LABEL_47;
      case 1u:
        -[DLWV2raySession setMetaLength:](
          self,
          "setMetaLength:",
          -[DLWV2raySession metaLength](self, "metaLength") | (unsigned int)v7);
        -[DLWV2raySession setState:](self, "setState:", 2);
        if ( (unsigned int)-[DLWV2raySession metaLength](self, "metaLength") < 0x201 )
          goto LABEL_48;
        v22 = +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("invalid metalen => %hu"),
                -[DLWV2raySession metaLength](self, "metaLength"));
        goto LABEL_62;
      case 2u:
        -[DLWMuxSession setStreamId:](self, "setStreamId:", (unsigned int)((_DWORD)v7 << 8));
        v8 = self;
        v9 = 3;
        goto LABEL_47;
      case 3u:
        -[DLWMuxSession setStreamId:](
          self,
          "setStreamId:",
          -[DLWMuxSession streamId](self, "streamId") | (unsigned int)v7);
        v8 = self;
        v9 = 4;
        goto LABEL_47;
      case 4u:
        -[DLWV2raySession setStatus:](self, "setStatus:", v7);
        -[DLWV2raySession setState:](self, "setState:", 5);
        if ( (unsigned __int8)(v7 - 5) > 0xFBu )
          goto LABEL_48;
        v22 = +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("unknown status => %u"),
                v7);
        goto LABEL_62;
      case 5u:
        -[DLWV2raySession setOption:](self, "setOption:", v7);
        if ( (unsigned int)-[DLWV2raySession metaLength](self, "metaLength") <= 4 )
          v10 = ((int)((_DWORD)v7 << 31) >> 31) & 6;
        else
          v10 = 9;
        -[DLWV2raySession setState:](self, "setState:", v10);
        if ( -[DLWV2raySession status](self, "status") == 3 )
        {
          v11 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
          -[DLWMuxSessionDelegate muxSession:didDisconnectWithStreamId:](
            v11,
            "muxSession:didDisconnectWithStreamId:",
            self,
            -[DLWMuxSession streamId](self, "streamId"));
          objc_release(v11);
        }
        goto LABEL_48;
      case 6u:
        -[DLWV2raySession setChunkLength:](self, "setChunkLength:", (unsigned int)((_DWORD)v7 << 8));
        v8 = self;
        v9 = 7;
        goto LABEL_47;
      case 7u:
        -[DLWV2raySession setChunkLength:](
          self,
          "setChunkLength:",
          -[DLWV2raySession chunkLength](self, "chunkLength") | (unsigned int)v7);
        if ( -[DLWV2raySession chunkLength](self, "chunkLength") )
          v9 = 15;
        else
          v9 = 0;
        goto LABEL_46;
      case 9u:
        if ( -[DLWV2raySession status](self, "status") == 1 || (_DWORD)v7 == 2 )
        {
          -[DLWV2raySession setNetwork:](self, "setNetwork:", v7);
          v9 = 13;
        }
        else
        {
          -[DLWV2raySession setChunkLength:](self, "setChunkLength:", (unsigned int)((_DWORD)v7 << 8));
          v9 = 7;
        }
        goto LABEL_46;
      case 0xAu:
        -[DLWV2raySession setAddressType:](self, "setAddressType:", v7);
        switch ( (_DWORD)v7 )
        {
          case 1:
            v19 = 4;
            goto LABEL_45;
          case 2:
            v9 = 11;
            goto LABEL_46;
          case 3:
            v19 = 16;
LABEL_45:
            -[DLWV2raySession setAddressLength:](self, "setAddressLength:", v19);
            v9 = 12;
LABEL_46:
            v8 = self;
LABEL_47:
            -[DLWV2raySession setState:](v8, "setState:", v9);
LABEL_48:
            ++a3;
            --v4;
LABEL_49:
            if ( !v4 )
              return;
            continue;
        }
        v22 = +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("unknown network type => %u"),
                v7);
LABEL_62:
        v23 = objc_retainAutoreleasedReturnValue(v22);
        -[DLWV2raySession closeWithReason:](self, "closeWithReason:", v23);
        objc_release(v23);
        return;
      case 0xBu:
        -[DLWV2raySession setAddressLength:](self, "setAddressLength:", v7);
        v8 = self;
        v9 = 12;
        goto LABEL_47;
      case 0xCu:
        if ( v4 < -[DLWV2raySession addressLength](self, "addressLength") )
        {
          -[DLWV2raySession setAddressLength:](
            self,
            "setAddressLength:",
            (unsigned __int16)(-[DLWV2raySession addressLength](self, "addressLength") - v4));
          return;
        }
        -[DLWV2raySession setState:](self, "setState:", 6);
        a3 += -[DLWV2raySession addressLength](self, "addressLength");
        v4 -= -[DLWV2raySession addressLength](self, "addressLength");
        -[DLWV2raySession setAddressLength:](self, "setAddressLength:", 0);
        goto LABEL_49;
      case 0xDu:
        v8 = self;
        v9 = 14;
        goto LABEL_47;
      case 0xEu:
        v8 = self;
        v9 = 10;
        goto LABEL_47;
      case 0xFu:
        v12 = v4;
        if ( v4 <= -[DLWV2raySession chunkLength](self, "chunkLength") )
          goto LABEL_25;
        v13 = -[DLWV2raySession chunkLength](self, "chunkLength");
        if ( !v13 )
        {
          v12 = 0;
          goto LABEL_57;
        }
        v12 = v13;
LABEL_25:
        if ( -[DLWV2raySession status](self, "status") != 2 && -[DLWV2raySession status](self, "status") != 1 )
          goto LABEL_57;
        if ( -[DLWV2raySession network](self, "network") != 2 )
          goto LABEL_54;
        v14 = -[DLWV2raySession chunkLength](self, "chunkLength");
        v15 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession fragPacket](self, "fragPacket"));
        v16 = v15;
        if ( v12 >= v14 )
        {
          objc_release(v15);
          if ( v16 )
          {
            v20 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession fragPacket](self, "fragPacket"));
            -[NSMutableData appendBytes:length:](v20, "appendBytes:length:", a3, v12);
            objc_release(v20);
            v18 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession fragPacket](self, "fragPacket"));
            -[DLWV2raySession setFragPacket:](self, "setFragPacket:", 0);
          }
          else
          {
LABEL_54:
            v18 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", a3, v12));
          }
          v21 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
          -[DLWMuxSessionDelegate muxSession:didReadData:withStreamId:](
            v21,
            "muxSession:didReadData:withStreamId:",
            self,
            v18,
            -[DLWMuxSession streamId](self, "streamId"));
          objc_release(v21);
        }
        else
        {
          objc_release(v15);
          if ( !v16 )
          {
            v17 = objc_retainAutoreleasedReturnValue(
                    +[NSMutableData dataWithCapacity:](
                      &OBJC_CLASS___NSMutableData,
                      "dataWithCapacity:",
                      -[DLWV2raySession chunkLength](self, "chunkLength")));
            -[DLWV2raySession setFragPacket:](self, "setFragPacket:", v17);
            objc_release(v17);
          }
          v18 = objc_retainAutoreleasedReturnValue(-[DLWV2raySession fragPacket](self, "fragPacket"));
          -[NSMutableData appendBytes:length:](v18, "appendBytes:length:", a3, v12);
        }
        objc_release(v18);
LABEL_57:
        a3 += v12;
        v4 -= v12;
        -[DLWV2raySession setChunkLength:](
          self,
          "setChunkLength:",
          (unsigned __int16)(-[DLWV2raySession chunkLength](self, "chunkLength") - v12));
        if ( !-[DLWV2raySession chunkLength](self, "chunkLength") )
          -[DLWV2raySession setState:](self, "setState:", 0);
        goto LABEL_49;
      default:
        goto LABEL_49;
    }
  }
}