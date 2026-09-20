// -[DLWHTTP2ProxyMessage rawHeaders] @ 0x1000f547c
NSArray *__cdecl -[DLWHTTP2ProxyMessage rawHeaders](DLWHTTP2ProxyMessage *self, SEL a2)
{
  return (NSArray *)objc_autoreleaseReturnValue(-[NSMutableArray copy](self->_rawHeaders, "copy"));
}
