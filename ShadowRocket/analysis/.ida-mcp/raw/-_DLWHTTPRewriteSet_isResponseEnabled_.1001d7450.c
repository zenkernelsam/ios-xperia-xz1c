// -[DLWHTTPRewriteSet isResponseEnabled] @ 0x1001d7450
bool __cdecl -[DLWHTTPRewriteSet isResponseEnabled](DLWHTTPRewriteSet *self, SEL a2)
{
  if ( !self->_responseEnabled )
    return 0;
  if ( self->_responseHeaderCount )
    return 1;
  return self->_responseBodyCount != 0;
}
