// -[DLWHTTPRewriteSet description] @ 0x1001d773c
id __cdecl -[DLWHTTPRewriteSet description](DLWHTTPRewriteSet *self, SEL a2)
{
  return +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("<%@> rules %ld response %d request %d"),
           objc_opt_class(self),
           -[NSMutableArray count](self->_rules, "count"),
           self->_responseEnabled,
           self->_requestEnabled);
}
