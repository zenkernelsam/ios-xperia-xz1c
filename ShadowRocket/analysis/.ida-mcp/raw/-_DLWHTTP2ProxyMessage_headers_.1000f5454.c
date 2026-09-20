// -[DLWHTTP2ProxyMessage headers] @ 0x1000f5454
NSDictionary *__cdecl -[DLWHTTP2ProxyMessage headers](DLWHTTP2ProxyMessage *self, SEL a2)
{
  -[DLWHTTP2ProxyMessage generateHeaders](self, "generateHeaders");
  return (NSDictionary *)objc_autoreleaseReturnValue(-[NSMutableDictionary copy](self->_headers, "copy"));
}
