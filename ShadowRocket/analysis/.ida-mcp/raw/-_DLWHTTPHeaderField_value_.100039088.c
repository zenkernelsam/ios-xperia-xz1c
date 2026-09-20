// -[DLWHTTPHeaderField value] @ 0x100039088
NSString *__cdecl -[DLWHTTPHeaderField value](DLWHTTPHeaderField *self, SEL a2)
{
  return (NSString *)-[NSMutableArray firstObject](self->_values, "firstObject");
}
