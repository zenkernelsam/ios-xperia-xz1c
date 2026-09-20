// -[DLWHTTPParserContext currentHeaderRange] @ 0x10001acfc
_NSRange __cdecl -[DLWHTTPParserContext currentHeaderRange](DLWHTTPParserContext *self, SEL a2)
{
  _NSRange result; // 0:x0.16

  result.length = self->_currentHeaderRange.length;
  result.location = self->_currentHeaderRange.location;
  return result;
}
