// -[DLWHTTPHeaderField addValue:] @ 0x100039034
void __cdecl -[DLWHTTPHeaderField addValue:](DLWHTTPHeaderField *self, SEL a2, id a3)
{
  -[NSMutableArray addObject:](self->_values, "addObject:", a3);
}
