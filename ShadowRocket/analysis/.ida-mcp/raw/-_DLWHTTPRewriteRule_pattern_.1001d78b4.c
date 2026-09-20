// -[DLWHTTPRewriteRule pattern] @ 0x1001d78b4
id __cdecl -[DLWHTTPRewriteRule pattern](DLWHTTPRewriteRule *self, SEL a2)
{
  return -[NSRegularExpression pattern](self->_regex, "pattern");
}
