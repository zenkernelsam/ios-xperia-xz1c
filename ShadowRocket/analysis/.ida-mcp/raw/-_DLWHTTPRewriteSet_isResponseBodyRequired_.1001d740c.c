// -[DLWHTTPRewriteSet isResponseBodyRequired] @ 0x1001d740c
bool __cdecl -[DLWHTTPRewriteSet isResponseBodyRequired](DLWHTTPRewriteSet *self, SEL a2)
{
  return self->_responseBodyCount != 0;
}
