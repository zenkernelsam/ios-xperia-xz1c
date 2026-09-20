// -[DLWHTTP2ProxyMessage setRawHeaders:] @ 0x1000f5494
void __cdecl -[DLWHTTP2ProxyMessage setRawHeaders:](DLWHTTP2ProxyMessage *self, SEL a2, id a3)
{
  NSMutableArray *v4; // x0
  NSMutableArray *rawHeaders; // x8

  v4 = (NSMutableArray *)objc_msgSend(a3, "mutableCopy");
  rawHeaders = self->_rawHeaders;
  self->_rawHeaders = v4;
  objc_release(rawHeaders);
  -[NSMutableDictionary removeAllObjects](self->_headers, "removeAllObjects");
  self->_headersFromRaw = 0;
}
