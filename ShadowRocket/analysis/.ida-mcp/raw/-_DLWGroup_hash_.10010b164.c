// -[DLWGroup hash] @ 0x10010b164
unsigned __int64 __cdecl -[DLWGroup hash](DLWGroup *self, SEL a2)
{
  NSString *v2; // x19
  NSUInteger v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWGroup name](self, "name"));
  v3 = -[NSString hash](v2, "hash");
  objc_release(v2);
  return v3;
}
