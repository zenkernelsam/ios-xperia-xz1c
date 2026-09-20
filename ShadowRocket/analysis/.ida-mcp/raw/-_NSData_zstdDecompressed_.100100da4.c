// -[NSData zstdDecompressed] @ 0x100100da4
id __cdecl -[NSData zstdDecompressed](NSData *self, SEL a2)
{
  size_t FrameContentSize; // x0
  size_t v4; // x20
  void *v5; // x19
  __int64 DStream; // x0
  id v7; // x20
  __int64 inited; // x0
  size_t v9; // x22
  void *v10; // x0
  void *v11; // x23
  __int64 v12; // x21
  void *v13; // x0
  void *v14; // x19
  __int64 v15; // x20
  _QWORD v17[2]; // [xsp+0h] [xbp-60h] BYREF
  __int64 v18; // [xsp+10h] [xbp-50h]
  const void *v19; // [xsp+18h] [xbp-48h] BYREF
  NSUInteger v20; // [xsp+20h] [xbp-40h]
  __int64 v21; // [xsp+28h] [xbp-38h]

  FrameContentSize = ZSTD_getFrameContentSize(
                       (void *)-[NSData bytes](objc_retainAutorelease(self), "bytes"),
                       -[NSData length](self, "length"));
  if ( FrameContentSize == -2 )
    goto LABEL_19;
  v4 = FrameContentSize;
  if ( FrameContentSize == -1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
    DStream = ZSTD_createDStream();
    v7 = (id)DStream;
    if ( DStream )
    {
      inited = ZSTD_initDStream(DStream);
      if ( (unsigned int)ZSTD_isError(inited) || (v9 = ZSTD_DStreamOutSize(), (v10 = malloc(v9)) == 0) )
      {
LABEL_12:
        ZSTD_freeDStream(v7);
        v7 = 0;
      }
      else
      {
        v11 = v10;
        v19 = -[NSData bytes](objc_retainAutorelease(self), "bytes");
        v20 = -[NSData length](self, "length");
        v21 = 0;
        while ( 1 )
        {
          v17[0] = v11;
          v17[1] = v9;
          v18 = 0;
          v12 = ZSTD_decompressStream(v7, v17, &v19);
          if ( (unsigned int)ZSTD_isError(v12) )
          {
LABEL_11:
            free(v11);
            goto LABEL_12;
          }
          objc_msgSend(v5, "appendBytes:length:", v11, v18);
          if ( !v12 && v21 == v20 )
            break;
          if ( v21 == v20 )
            goto LABEL_11;
        }
        free(v11);
        ZSTD_freeDStream(v7);
        v7 = objc_retain(v5);
      }
    }
    objc_release(v5);
    return objc_autoreleaseReturnValue(v7);
  }
  if ( FrameContentSize <= 1 )
    FrameContentSize = 1;
  v13 = malloc(FrameContentSize);
  if ( !v13 )
  {
LABEL_19:
    v7 = 0;
    return objc_autoreleaseReturnValue(v7);
  }
  v14 = v13;
  v15 = ZSTD_decompress(
          v13,
          v4,
          -[NSData bytes](objc_retainAutorelease(self), "bytes"),
          -[NSData length](self, "length"));
  if ( (unsigned int)((__int64 (*)(void))ZSTD_isError)() )
  {
    free(v14);
    goto LABEL_19;
  }
  return objc_autoreleaseReturnValue(
           objc_retainAutoreleasedReturnValue(
             +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
               &OBJC_CLASS___NSData,
               "dataWithBytesNoCopy:length:freeWhenDone:",
               v14,
               v15,
               1)));
}
