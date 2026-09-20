// -[DLWHTTPRewriteSet isRequestBodyRequired] @ 0x1001d73fc
bool __cdecl -[DLWHTTPRewriteSet isRequestBodyRequired](DLWHTTPRewriteSet *self, SEL a2)
{
  return self->_requestBodyCount != 0;
}
