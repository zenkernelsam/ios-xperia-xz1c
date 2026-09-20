// -[DLWDNSResult hasEch] @ 0x100147fd8
bool __cdecl -[DLWDNSResult hasEch](DLWDNSResult *self, SEL a2)
{
  NSData *v2; // x0
  bool v3; // w19

  v2 = objc_retainAutoreleasedReturnValue(-[DLWDNSResult ech](self, "ech"));
  v3 = v2 != 0;
  objc_release(v2);
  return v3;
}
