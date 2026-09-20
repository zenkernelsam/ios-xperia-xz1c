// -[DLWAnyTLSSession parseFrameWithBuffer:length:] @ 0x10004a6e0 size=0x298
void __cdecl -[DLWAnyTLSSession parseFrameWithBuffer:length:](
        DLWAnyTLSSession *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4)
{
  const char *v4; // x20
  const char *v6; // x24
  unsigned int v7; // w8
  int state; // w9
  unsigned int v9; // w8
  signed __int64 chunkLength; // x21
  int cmd; // w8
  int v13; // w8
  unsigned __int16 v14; // w8
  NSData *v15; // x22
  DLWMuxSessionDelegate *v16; // x23

  if ( (__int64)a4 >= 1 )
  {
    v4 = a3;
    v6 = &a3[a4];
    while ( 1 )
    {
      v7 = *(unsigned __int8 *)v4;
      state = self->state;
      if ( state > 3 )
        break;
      if ( state > 1 )
      {
        if ( state == 2 )
        {
          self->state = 3;
          v9 = self->streamId | (v7 << 16);
        }
        else
        {
          self->state = 4;
          v9 = self->streamId | (v7 << 8);
        }
LABEL_30:
        self->streamId = v9;
        goto LABEL_31;
      }
      if ( !state )
      {
        if ( v7 >= 0xB )
        {
          self->flags |= 0x40u;
          return;
        }
        self->cmd = v7;
        self->state = 1;
        goto LABEL_31;
      }
      if ( state == 1 )
      {
        self->state = 2;
        v9 = v7 << 24;
        goto LABEL_30;
      }
LABEL_32:
      if ( v4 >= v6 )
        return;
    }
    if ( state > 5 )
    {
      if ( state != 6 )
      {
        if ( state == 7 )
        {
          self->state = 7;
          if ( v6 - v4 >= (unsigned __int64)self->chunkLength )
            chunkLength = self->chunkLength;
          else
            chunkLength = v6 - v4;
          cmd = self->cmd;
          if ( (unsigned int)(cmd - 5) < 3 || cmd == 10 )
          {
            -[DLWAnyTLSSession handleMessageWithBuffer:length:](
              self,
              "handleMessageWithBuffer:length:",
              v4,
              chunkLength);
          }
          else if ( cmd == 2 && (self->flags & 0x100) == 0 )
          {
            v15 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v4, chunkLength));
            v16 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
            -[DLWMuxSessionDelegate muxSession:didReadData:withStreamId:](
              v16,
              "muxSession:didReadData:withStreamId:",
              self,
              v15,
              self->streamId);
            objc_release(v16);
            objc_release(v15);
          }
          v4 += chunkLength;
          v13 = self->chunkLength;
          self->chunkLength = v13 - chunkLength;
          if ( v13 == (unsigned __int16)chunkLength )
          {
            self->state = 0;
            -[DLWAnyTLSSession handleFrameWithZero:](self, "handleFrameWithZero:", 0);
          }
        }
        goto LABEL_32;
      }
      v14 = self->chunkLength | v7;
      self->chunkLength = v14;
      if ( v14 )
      {
        self->state = 7;
      }
      else
      {
        self->state = 0;
        -[DLWAnyTLSSession handleFrameWithZero:](self, "handleFrameWithZero:", 1);
      }
      goto LABEL_31;
    }
    if ( state == 4 )
    {
      self->state = 5;
      v9 = self->streamId | v7;
      goto LABEL_30;
    }
    self->state = 6;
    self->chunkLength = (_WORD)v7 << 8;
LABEL_31:
    ++v4;
    goto LABEL_32;
  }
}