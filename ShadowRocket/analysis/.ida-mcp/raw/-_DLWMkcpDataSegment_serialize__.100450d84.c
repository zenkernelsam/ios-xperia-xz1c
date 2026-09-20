// -[DLWMkcpDataSegment serialize:] @ 0x100450d84
void __cdecl -[DLWMkcpDataSegment serialize:](DLWMkcpDataSegment *self, SEL a2, id a3)
{
  id v4; // x19
  NSData *v5; // x21
  NSData *v6; // x20
  unsigned int v7; // [xsp+8h] [xbp-28h] BYREF
  unsigned __int8 v8; // [xsp+Dh] [xbp-23h] BYREF
  __int16 v9; // [xsp+Eh] [xbp-22h] BYREF

  v4 = objc_retain(a3);
  v9 = __rev16(-[DLWMkcpSegment conv](self, "conv"));
  objc_msgSend(v4, "appendBytes:length:", &v9, 2);
  v8 = 1;
  objc_msgSend(v4, "appendBytes:length:", &v8, 1);
  v8 = -[DLWMkcpSegment option](self, "option");
  objc_msgSend(v4, "appendBytes:length:", &v8, 1);
  v7 = bswap32(-[DLWMkcpDataSegment timestamp](self, "timestamp"));
  objc_msgSend(v4, "appendBytes:length:", &v7, 4);
  v7 = bswap32(-[DLWMkcpDataSegment number](self, "number"));
  objc_msgSend(v4, "appendBytes:length:", &v7, 4);
  v7 = bswap32(-[DLWMkcpDataSegment sendingNext](self, "sendingNext"));
  objc_msgSend(v4, "appendBytes:length:", &v7, 4);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMkcpDataSegment payload](self, "payload"));
  v9 = bswap32((unsigned int)-[NSData length](v5, "length")) >> 16;
  objc_release(v5);
  objc_msgSend(v4, "appendBytes:length:", &v9, 2);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWMkcpDataSegment payload](self, "payload"));
  objc_msgSend(v4, "appendData:", v6);
  objc_release(v4);
  objc_release(v6);
}
