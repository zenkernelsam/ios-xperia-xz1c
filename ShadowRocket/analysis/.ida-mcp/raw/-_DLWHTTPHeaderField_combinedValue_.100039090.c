// -[DLWHTTPHeaderField combinedValue] @ 0x100039090
NSString *__cdecl -[DLWHTTPHeaderField combinedValue](DLWHTTPHeaderField *self, SEL a2)
{
  void *v3; // x0
  const __CFString *v4; // x2

  if ( (unsigned __int64)-[NSMutableArray count](self->_values, "count") > 1 )
  {
    if ( -[NSString caseInsensitiveCompare:](self->_name, "caseInsensitiveCompare:", CFSTR("Cookie")) )
      v4 = CFSTR(", ");
    else
      v4 = CFSTR("; ");
    v3 = objc_retainAutoreleasedReturnValue(-[NSMutableArray componentsJoinedByString:](self->_values, "componentsJoinedByString:", v4));
  }
  else
  {
    v3 = objc_retainAutoreleasedReturnValue(-[NSMutableArray firstObject](self->_values, "firstObject"));
  }
  return (NSString *)objc_autoreleaseReturnValue(v3);
}
