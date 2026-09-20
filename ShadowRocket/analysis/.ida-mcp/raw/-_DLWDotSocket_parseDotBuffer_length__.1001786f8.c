// -[DLWDotSocket parseDotBuffer:length:] @ 0x1001786f8 size=0x230
void __cdecl -[DLWDotSocket parseDotBuffer:length:](DLWDotSocket *self, SEL a2, const char *a3, unsigned __int64 a4)
{
  unsigned __int64 v4; // x19
  int v7; // w22
  unsigned int v8; // w0
  DLWDotSocket *v9; // x0
  __int64 v10; // x2
  unsigned __int64 v11; // x22
  unsigned int v12; // w24
  NSMutableData *v13; // x0
  NSMutableData *v14; // x23
  NSUInteger v15; // x24
  NSMutableData *v16; // x23
  NSMutableData *v17; // x23
  NSMutableData *v18; // x23

  if ( a4 )
  {
    v4 = a4;
    while ( 1 )
    {
      v7 = *(unsigned __int8 *)a3;
      v8 = -[DLWDotSocket state](self, "state");
      if ( v8 == 2 )
      {
        v11 = v4;
        if ( v4 > -[DLWDotSocket chunkLength](self, "chunkLength") )
          v11 = -[DLWDotSocket chunkLength](self, "chunkLength");
        v12 = -[DLWDotSocket chunkLength](self, "chunkLength");
        v13 = objc_retainAutoreleasedReturnValue(-[DLWDotSocket packet](self, "packet"));
        v14 = v13;
        if ( v11 == v12 )
        {
          v15 = -[NSMutableData length](v13, "length");
          objc_release(v14);
          if ( v15 )
          {
            v16 = objc_retainAutoreleasedReturnValue(-[DLWDotSocket packet](self, "packet"));
            -[NSMutableData appendBytes:length:](v16, "appendBytes:length:", a3, v11);
            objc_release(v16);
            v17 = objc_retainAutoreleasedReturnValue(-[DLWDotSocket packet](self, "packet"));
            -[DLWDotSocket setPacket:](self, "setPacket:", 0);
          }
          else
          {
            v17 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", a3, v11));
          }
          -[DLWDotSocket notifyDidReceiveData:](self, "notifyDidReceiveData:", v17);
        }
        else
        {
          objc_release(v13);
          if ( !v14 )
          {
            v18 = objc_retainAutoreleasedReturnValue(
                    +[NSMutableData dataWithCapacity:](
                      &OBJC_CLASS___NSMutableData,
                      "dataWithCapacity:",
                      -[DLWDotSocket chunkLength](self, "chunkLength")));
            -[DLWDotSocket setPacket:](self, "setPacket:", v18);
            objc_release(v18);
          }
          v17 = objc_retainAutoreleasedReturnValue(-[DLWDotSocket packet](self, "packet"));
          -[NSMutableData appendBytes:length:](v17, "appendBytes:length:", a3, v11);
        }
        objc_release(v17);
        a3 += v11;
        v4 -= v11;
        -[DLWDotSocket setChunkLength:](
          self,
          "setChunkLength:",
          (unsigned __int16)(-[DLWDotSocket chunkLength](self, "chunkLength") - v11));
        if ( -[DLWDotSocket chunkLength](self, "chunkLength") )
          goto LABEL_21;
        -[DLWDotSocket setState:](self, "setState:", 0);
        if ( !v4 )
          return;
      }
      else
      {
        if ( v8 == 1 )
        {
          -[DLWDotSocket setChunkLength:](
            self,
            "setChunkLength:",
            (unsigned int)-[DLWDotSocket chunkLength](self, "chunkLength") | v7);
          v9 = self;
          v10 = 2;
          goto LABEL_8;
        }
        if ( v8 )
        {
LABEL_21:
          if ( !v4 )
            return;
        }
        else
        {
          -[DLWDotSocket setChunkLength:](self, "setChunkLength:", (unsigned int)(v7 << 8));
          v9 = self;
          v10 = 1;
LABEL_8:
          -[DLWDotSocket setState:](v9, "setState:", v10);
          ++a3;
          if ( !--v4 )
            return;
        }
      }
    }
  }
}