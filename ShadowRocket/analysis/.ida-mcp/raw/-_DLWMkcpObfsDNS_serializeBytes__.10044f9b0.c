// -[DLWMkcpObfsDNS serializeBytes:] @ 0x10044f9b0
void __cdecl -[DLWMkcpObfsDNS serializeBytes:](DLWMkcpObfsDNS *self, SEL a2, char *a3)
{
  unsigned int v5; // w21
  NSMutableData *v6; // x21
  NSMutableData *v7; // x21
  const void *v8; // x22
  NSMutableData *v9; // x20
  __int16 v10; // [xsp+Eh] [xbp-22h] BYREF

  v5 = -[DLWMkcpObfsDNS number](self, "number");
  -[DLWMkcpObfsDNS setNumber:](self, "setNumber:", (unsigned __int16)(v5 + 1));
  v10 = __rev16(v5);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWMkcpObfsDNS rr](self, "rr"));
  -[NSMutableData replaceBytesInRange:withBytes:length:](v6, "replaceBytesInRange:withBytes:length:", 0, 2, &v10, 2);
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMkcpObfsDNS rr](self, "rr"));
  v8 = -[NSMutableData bytes](objc_retainAutorelease(v7), "bytes");
  v9 = objc_retainAutoreleasedReturnValue(-[DLWMkcpObfsDNS rr](self, "rr"));
  memcpy(a3, v8, -[NSMutableData length](v9, "length"));
  objc_release(v9);
  objc_release(v7);
}
