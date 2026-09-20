// -[DLWBytesGenerator size] @ 0x100153510
unsigned __int64 __cdecl -[DLWBytesGenerator size](DLWBytesGenerator *self, SEL a2)
{
  NSData *v2; // x19
  NSUInteger v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWBytesGenerator value](self, "value"));
  v3 = -[NSData length](v2, "length");
  objc_release(v2);
  return v3;
}
