// -[DLWServer hash] @ 0x10006501c
unsigned __int64 __cdecl -[DLWServer hash](DLWServer *self, SEL a2)
{
  NSString *v2; // x19
  NSUInteger v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](self, "uuid"));
  v3 = -[NSString hash](v2, "hash");
  objc_release(v2);
  return v3;
}
