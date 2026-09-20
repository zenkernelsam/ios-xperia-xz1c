// -[DLWHTTP2ProxyMessage setHeaders:] @ 0x1000f54d4
void __cdecl -[DLWHTTP2ProxyMessage setHeaders:](DLWHTTP2ProxyMessage *self, SEL a2, id a3)
{
  NSMutableDictionary *headers; // x20
  id v5; // x21
  NSMutableArray *rawHeaders; // x0
  _QWORD v7[5]; // [xsp+8h] [xbp-48h] BYREF

  headers = self->_headers;
  v5 = objc_retain(a3);
  -[NSMutableDictionary removeAllObjects](headers, "removeAllObjects");
  v7[0] = _NSConcreteStackBlock;
  v7[1] = 3254779904LL;
  v7[2] = sub_1000F556C;
  v7[3] = &unk_100718398;
  v7[4] = self;
  objc_msgSend(v5, "enumerateKeysAndObjectsUsingBlock:", v7);
  objc_release(v5);
  rawHeaders = self->_rawHeaders;
  self->_rawHeaders = 0;
  objc_release(rawHeaders);
  self->_headersFromRaw = 0;
}
