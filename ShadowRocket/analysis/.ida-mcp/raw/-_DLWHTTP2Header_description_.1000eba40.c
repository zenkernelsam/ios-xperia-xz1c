// -[DLWHTTP2Header description] @ 0x1000eba40
id __cdecl -[DLWHTTP2Header description](DLWHTTP2Header *self, SEL a2)
{
  NSString *v3; // x21
  NSString *v4; // x19
  NSString *v5; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2Header name](self, "name"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2Header value](self, "value"));
  v5 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@:%@"), v3, v4));
  objc_release(v4);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v5);
}
