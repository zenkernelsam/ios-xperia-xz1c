// -[DLWMkcpObfsDNS size] @ 0x10044f974
unsigned __int16 __cdecl -[DLWMkcpObfsDNS size](DLWMkcpObfsDNS *self, SEL a2)
{
  NSMutableData *v2; // x19
  unsigned __int16 v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWMkcpObfsDNS rr](self, "rr"));
  v3 = (unsigned __int16)-[NSMutableData length](v2, "length");
  objc_release(v2);
  return v3;
}
