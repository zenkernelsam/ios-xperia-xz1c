// -[DLWHTTPMessage removeHeaderFields] @ 0x100039b64
void __cdecl -[DLWHTTPMessage removeHeaderFields](DLWHTTPMessage *self, SEL a2)
{
  -[NSMutableDictionary removeAllObjects](self->_headerFields, "removeAllObjects");
}
