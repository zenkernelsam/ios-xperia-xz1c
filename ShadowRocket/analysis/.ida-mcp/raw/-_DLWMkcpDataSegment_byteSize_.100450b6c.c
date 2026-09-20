// -[DLWMkcpDataSegment byteSize] @ 0x100450b6c
signed __int64 __cdecl -[DLWMkcpDataSegment byteSize](DLWMkcpDataSegment *self, SEL a2)
{
  NSData *v2; // x19
  signed __int64 v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWMkcpDataSegment payload](self, "payload"));
  v3 = -[NSData length](v2, "length");
  objc_release(v2);
  return v3 + 18;
}
