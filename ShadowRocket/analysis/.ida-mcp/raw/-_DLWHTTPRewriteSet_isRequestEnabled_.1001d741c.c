// -[DLWHTTPRewriteSet isRequestEnabled] @ 0x1001d741c
bool __cdecl -[DLWHTTPRewriteSet isRequestEnabled](DLWHTTPRewriteSet *self, SEL a2)
{
  if ( !self->_requestEnabled )
    return 0;
  if ( self->_requestHeaderCount )
    return 1;
  return self->_requestBodyCount != 0;
}
