// -[DLWMkcpObfsDNS serialize:] @ 0x10044fa88
void __cdecl -[DLWMkcpObfsDNS serialize:](DLWMkcpObfsDNS *self, SEL a2, id a3)
{
  id v4; // x20
  NSMutableData *v5; // x21
  void *v6; // x22
  NSMutableData *v7; // x19

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMkcpObfsDNS rr](self, "rr"));
  v6 = -[NSMutableData bytes](objc_retainAutorelease(v5), "bytes");
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMkcpObfsDNS rr](self, "rr"));
  objc_msgSend(v4, "replaceBytesInRange:withBytes:length:", 0, 0, v6, -[NSMutableData length](v7, "length"));
  objc_release(v4);
  objc_release(v7);
  objc_release(v5);
}
