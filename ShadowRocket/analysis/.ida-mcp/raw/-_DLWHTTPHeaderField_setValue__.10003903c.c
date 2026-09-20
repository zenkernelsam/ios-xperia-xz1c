// -[DLWHTTPHeaderField setValue:] @ 0x10003903c
void __cdecl -[DLWHTTPHeaderField setValue:](DLWHTTPHeaderField *self, SEL a2, id a3)
{
  NSMutableArray *values; // x20
  id v5; // x21

  values = self->_values;
  v5 = objc_retain(a3);
  -[NSMutableArray removeAllObjects](values, "removeAllObjects");
  -[NSMutableArray addObject:](self->_values, "addObject:", v5);
  objc_release(v5);
}
