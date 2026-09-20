// -[NSData brotliDecompressedAllowPartialInput:] @ 0x100244964
id __cdecl -[NSData brotliDecompressedAllowPartialInput:](NSData *self, SEL a2, bool a3)
{
  _BOOL4 v3; // w19
  void *v5; // x21
  __int64 Instance; // x22
  NSMutableData *v7; // x20
  int v8; // w0
  int v9; // w23
  __int64 v10; // x3
  NSMutableData *v11; // x19
  void *v13; // [xsp+8h] [xbp-68h] BYREF
  __int64 v14; // [xsp+10h] [xbp-60h] BYREF
  __int64 v15; // [xsp+18h] [xbp-58h] BYREF
  _BYTE *v16; // [xsp+20h] [xbp-50h] BYREF
  NSUInteger v17; // [xsp+28h] [xbp-48h] BYREF

  v3 = a3;
  v17 = -[NSData length](self, "length");
  v16 = -[NSData bytes](objc_retainAutorelease(self), "bytes");
  v5 = malloc(0x2000u);
  Instance = BrotliDecoderCreateInstance(0, 0, 0);
  v7 = 0;
  v15 = 0;
  while ( 1 )
  {
    v13 = v5;
    v14 = 0x2000;
    v8 = BrotliDecoderDecompressStream(Instance, &v17, &v16, &v14, &v13, &v15);
    v9 = v8;
    v10 = 0x2000 - v14;
    if ( (v8 & 0xFFFFFFFE) != 2 )
      break;
    if ( v7 )
      -[NSMutableData appendBytes:length:](v7, "appendBytes:length:", v5, v10);
    else
      v7 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithBytes:length:](&OBJC_CLASS___NSMutableData, "dataWithBytes:length:", v5, v10));
    if ( v9 != 3 )
      goto LABEL_11;
  }
  if ( v8 == 1 )
  {
    if ( !v7 )
    {
      v7 = objc_retainAutoreleasedReturnValue(
             +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
               &OBJC_CLASS___NSData,
               "dataWithBytesNoCopy:length:freeWhenDone:",
               v5,
               v15,
               1));
      BrotliDecoderDestroyInstance(Instance);
      goto LABEL_16;
    }
    -[NSMutableData appendBytes:length:](v7, "appendBytes:length:", v5, v10);
  }
LABEL_11:
  BrotliDecoderDestroyInstance(Instance);
  free(v5);
  if ( v9 != 1 && (v9 != 2 || !v3) )
  {
    v11 = 0;
    goto LABEL_17;
  }
LABEL_16:
  v7 = objc_retain(v7);
  v11 = v7;
LABEL_17:
  objc_release(v7);
  return objc_autoreleaseReturnValue(v11);
}
