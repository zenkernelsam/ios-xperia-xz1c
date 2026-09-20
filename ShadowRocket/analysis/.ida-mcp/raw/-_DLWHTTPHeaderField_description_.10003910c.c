// -[DLWHTTPHeaderField description] @ 0x10003910c
id __cdecl -[DLWHTTPHeaderField description](DLWHTTPHeaderField *self, SEL a2)
{
  NSString *name; // x21
  NSString *v3; // x20
  NSString *v4; // x19

  name = self->_name;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTPHeaderField combinedValue](self, "combinedValue"));
  v4 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@: %@"), name, v3));
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}
