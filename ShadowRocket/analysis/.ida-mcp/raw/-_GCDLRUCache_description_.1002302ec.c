// -[GCDLRUCache description] @ 0x1002302ec
id __cdecl -[GCDLRUCache description](GCDLRUCache *self, SEL a2)
{
  return +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("<%@: %p>"),
           -[GCDLRUCache class](self, "class"),
           self);
}
