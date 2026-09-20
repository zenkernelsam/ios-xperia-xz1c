// -[DLWSnappyStreamReader input:length:] @ 0x1003f40cc
int __cdecl -[DLWSnappyStreamReader input:length:](
        DLWSnappyStreamReader *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4)
{
  NSMutableData *v4; // x20
  __int64 v7; // x22
  int v8; // w0
  NSMutableData *v9; // x22
  NSUInteger v10; // x24
  size_t v11; // x23
  NSMutableData *v12; // x22
  NSMutableData *v13; // x22
  void *v14; // x24
  NSMutableData *v15; // x22
  DLWSnappyStreamReader *v16; // x0
  __int64 v17; // x2
  int v18; // w22
  void (__fastcall **v19)(id, void *, _QWORD); // x22
  NSMutableData *v20; // x22
  NSMutableData *v21; // x22
  int v22; // w23
  NSMutableData *v23; // x22
  void *v24; // x0
  int v25; // w23
  __int64 v26; // x23
  NSMutableData *v27; // x22
  NSMutableData *v28; // x23
  void *v29; // x0
  NSMutableData *v30; // x22
  NSMutableData *v31; // x22
  NSMutableData *v32; // x22
  __int64 v34; // [xsp+8h] [xbp-58h] BYREF

  v4 = (NSMutableData *)a4;
  if ( a4 )
  {
    do
    {
      v7 = *(unsigned __int8 *)a3;
      v8 = -[DLWSnappyStreamReader state](self, "state");
      if ( v8 <= 3 )
      {
        if ( v8 > 1 )
        {
          if ( v8 == 2 )
          {
            -[DLWSnappyStreamReader setChunklen:](
              self,
              "setChunklen:",
              -[DLWSnappyStreamReader chunklen](self, "chunklen") | ((_DWORD)v7 << 8));
            v16 = self;
            v17 = 3;
          }
          else
          {
            -[DLWSnappyStreamReader setChunklen:](
              self,
              "setChunklen:",
              -[DLWSnappyStreamReader chunklen](self, "chunklen") | ((_DWORD)v7 << 16));
            if ( -[DLWSnappyStreamReader chunkid](self, "chunkid") == 255 )
              v17 = 8;
            else
              v17 = 4;
            v16 = self;
          }
          goto LABEL_26;
        }
        if ( !v8 )
        {
          -[DLWSnappyStreamReader setChunkid:](self, "setChunkid:", v7);
          v16 = self;
          v17 = 1;
          goto LABEL_26;
        }
        if ( v8 == 1 )
        {
          -[DLWSnappyStreamReader setChunklen:](self, "setChunklen:", v7);
          v16 = self;
          v17 = 2;
LABEL_26:
          -[DLWSnappyStreamReader setState:](v16, "setState:", v17);
          a3 = (char *)a3 + 1;
          v4 = (NSMutableData *)((char *)v4 - 1);
        }
      }
      else
      {
        if ( v8 <= 5 )
        {
          if ( v8 == 4 )
          {
            -[DLWSnappyStreamReader setChunksum:](self, "setChunksum:", v7);
            v16 = self;
            v17 = 5;
          }
          else
          {
            -[DLWSnappyStreamReader setChunksum:](
              self,
              "setChunksum:",
              -[DLWSnappyStreamReader chunksum](self, "chunksum") | ((_DWORD)v7 << 8));
            v16 = self;
            v17 = 6;
          }
          goto LABEL_26;
        }
        switch ( v8 )
        {
          case 6:
            -[DLWSnappyStreamReader setChunksum:](
              self,
              "setChunksum:",
              -[DLWSnappyStreamReader chunksum](self, "chunksum") | ((_DWORD)v7 << 16));
            v16 = self;
            v17 = 7;
            goto LABEL_26;
          case 7:
            -[DLWSnappyStreamReader setChunksum:](
              self,
              "setChunksum:",
              -[DLWSnappyStreamReader chunksum](self, "chunksum") | ((_DWORD)v7 << 24));
            -[DLWSnappyStreamReader setChunklen:](
              self,
              "setChunklen:",
              -[DLWSnappyStreamReader chunklen](self, "chunklen") - 4);
            v16 = self;
            v17 = 8;
            goto LABEL_26;
          case 8:
            if ( (unsigned __int64)v4 < -[DLWSnappyStreamReader chunklen](self, "chunklen") )
            {
              -[DLWSnappyStreamReader setChunklen:](
                self,
                "setChunklen:",
                -[DLWSnappyStreamReader chunklen](self, "chunklen") - (unsigned int)v4);
              v31 = objc_retainAutoreleasedReturnValue(-[DLWSnappyStreamReader chunk](self, "chunk"));
              -[NSMutableData appendBytes:length:](v31, "appendBytes:length:", a3, v4);
              objc_release(v31);
              LODWORD(v4) = 0;
              return (int)v4;
            }
            LODWORD(v11) = -[DLWSnappyStreamReader chunklen](self, "chunklen");
            v9 = objc_retainAutoreleasedReturnValue(-[DLWSnappyStreamReader chunk](self, "chunk"));
            v10 = -[NSMutableData length](v9, "length");
            v11 = (unsigned int)v11;
            objc_release(v9);
            if ( v10 )
            {
              v12 = objc_retainAutoreleasedReturnValue(-[DLWSnappyStreamReader chunk](self, "chunk"));
              -[NSMutableData appendBytes:length:](v12, "appendBytes:length:", a3, (unsigned int)v11);
              objc_release(v12);
              v13 = objc_retainAutoreleasedReturnValue(-[DLWSnappyStreamReader chunk](self, "chunk"));
              v14 = -[NSMutableData mutableBytes](objc_retainAutorelease(v13), "mutableBytes");
              objc_release(v13);
              v15 = objc_retainAutoreleasedReturnValue(-[DLWSnappyStreamReader chunk](self, "chunk"));
              v11 = -[NSMutableData length](v15, "length");
              objc_release(v15);
            }
            else
            {
              v14 = (void *)a3;
            }
            if ( -[DLWSnappyStreamReader chunkid](self, "chunkid") == 255 )
            {
              if ( memcmp(v14, SNAPPY_MAGIC_BODY, v11) )
              {
                v4 = objc_retainAutoreleasedReturnValue(-[DLWSnappyStreamReader chunk](self, "chunk"));
                -[NSMutableData setLength:](v4, "setLength:", 0);
                objc_release(v4);
                -[DLWSnappyStreamReader setState:](self, "setState:", 0);
                LODWORD(v4) = -4;
                return (int)v4;
              }
            }
            else
            {
              if ( !-[DLWSnappyStreamReader chunkid](self, "chunkid") )
              {
                snappy_uncompressed_length(v14, v11, &v34);
                v20 = objc_retainAutoreleasedReturnValue(-[DLWSnappyStreamReader data](self, "data"));
                -[NSMutableData setLength:](v20, "setLength:", v34);
                objc_release(v20);
                v21 = objc_retainAutoreleasedReturnValue(-[DLWSnappyStreamReader data](self, "data"));
                v22 = snappy_uncompress(
                        v14,
                        v11,
                        -[NSMutableData mutableBytes](objc_retainAutorelease(v21), "mutableBytes"),
                        &v34);
                objc_release(v21);
                if ( v22 )
                {
                  v32 = objc_retainAutoreleasedReturnValue(-[DLWSnappyStreamReader chunk](self, "chunk"));
                  -[NSMutableData setLength:](v32, "setLength:", 0);
                  LODWORD(v4) = -3;
LABEL_46:
                  objc_release(v32);
                  -[DLWSnappyStreamReader setState:](self, "setState:", 0);
                  return (int)v4;
                }
                v23 = objc_retainAutoreleasedReturnValue(-[DLWSnappyStreamReader data](self, "data"));
                v24 = -[NSMutableData mutableBytes](objc_retainAutorelease(v23), "mutableBytes");
                v25 = snappy_crc32_sum(v24, v34);
                objc_release(v23);
                if ( v25 != -[DLWSnappyStreamReader chunksum](self, "chunksum") )
                {
                  v32 = objc_retainAutoreleasedReturnValue(-[DLWSnappyStreamReader chunk](self, "chunk"));
                  -[NSMutableData setLength:](v32, "setLength:", 0);
                  LODWORD(v4) = -2;
                  goto LABEL_46;
                }
                v26 = v34;
                v27 = objc_retainAutoreleasedReturnValue(-[DLWSnappyStreamReader data](self, "data"));
                -[NSMutableData setLength:](v27, "setLength:", v26);
                objc_release(v27);
                v19 = (void (__fastcall **)(id, void *, _QWORD))objc_retainAutoreleasedReturnValue(-[DLWSnappyStreamReader block](self, "block"));
                v28 = objc_retainAutoreleasedReturnValue(-[DLWSnappyStreamReader data](self, "data"));
                v29 = -[NSMutableData mutableBytes](objc_retainAutorelease(v28), "mutableBytes");
                v19[2](v19, v29, v34);
                objc_release(v28);
                goto LABEL_40;
              }
              if ( -[DLWSnappyStreamReader chunkid](self, "chunkid") == 1 )
              {
                v18 = snappy_crc32_sum(v14, v11);
                if ( v18 != -[DLWSnappyStreamReader chunksum](self, "chunksum") )
                {
                  v4 = objc_retainAutoreleasedReturnValue(-[DLWSnappyStreamReader chunk](self, "chunk"));
                  -[NSMutableData setLength:](v4, "setLength:", 0);
                  objc_release(v4);
                  -[DLWSnappyStreamReader setState:](self, "setState:", 0);
                  LODWORD(v4) = -2;
                  return (int)v4;
                }
                v19 = (void (__fastcall **)(id, void *, _QWORD))objc_retainAutoreleasedReturnValue(-[DLWSnappyStreamReader block](self, "block"));
                v19[2](v19, v14, v11);
LABEL_40:
                objc_release(v19);
              }
              else if ( -[DLWSnappyStreamReader chunkid](self, "chunkid") != 254 )
              {
                v4 = objc_retainAutoreleasedReturnValue(-[DLWSnappyStreamReader chunk](self, "chunk"));
                -[NSMutableData setLength:](v4, "setLength:", 0);
                objc_release(v4);
                -[DLWSnappyStreamReader setState:](self, "setState:", 0);
                LODWORD(v4) = -1;
                return (int)v4;
              }
            }
            v30 = objc_retainAutoreleasedReturnValue(-[DLWSnappyStreamReader chunk](self, "chunk"));
            -[NSMutableData setLength:](v30, "setLength:", 0);
            objc_release(v30);
            a3 = (char *)a3 + -[DLWSnappyStreamReader chunklen](self, "chunklen");
            v4 = (NSMutableData *)((char *)v4 - -[DLWSnappyStreamReader chunklen](self, "chunklen"));
            -[DLWSnappyStreamReader setState:](self, "setState:", 0);
            break;
        }
      }
    }
    while ( v4 );
  }
  return (int)v4;
}
