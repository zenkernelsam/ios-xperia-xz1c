// -[DLWHTTP2DataBuffer init] @ 0x1000eb74c
DLWHTTP2DataBuffer *__cdecl -[DLWHTTP2DataBuffer init](DLWHTTP2DataBuffer *self, SEL a2)
{
  DLWHTTP2DataBuffer *v2; // x19
  NSMutableArray *v3; // x0
  NSMutableArray *chunks; // x8
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWHTTP2DataBuffer;
  v2 = -[DLWHTTP2DataBuffer init](&v6, "init");
  if ( v2 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
    chunks = v2->_chunks;
    v2->_chunks = v3;
    objc_release(chunks);
    v2->_chunkOffset = 0;
    v2->_totalBytes = 0;
    v2->_bytesSent = 0;
  }
  return v2;
}
