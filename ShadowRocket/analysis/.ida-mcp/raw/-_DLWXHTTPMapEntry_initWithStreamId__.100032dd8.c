// -[DLWXHTTPMapEntry initWithStreamId:] @ 0x100032dd8
DLWXHTTPMapEntry *__cdecl -[DLWXHTTPMapEntry initWithStreamId:](DLWXHTTPMapEntry *self, SEL a2, unsigned int a3)
{
  DLWXHTTPMapEntry *result; // x0
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWXHTTPMapEntry;
  result = -[DLWXHTTPMapEntry init](&v5, "init");
  if ( result )
  {
    result->_streamId = a3;
    result->_downloadId = -1;
    result->_uploadId = -1;
  }
  return result;
}
