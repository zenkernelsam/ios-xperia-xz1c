// -[NSMutableData prependData:] @ 0x10001adb8
void __cdecl -[NSMutableData prependData:](NSMutableData *self, SEL a2, id a3)
{
  id v4; // x0
  void *v5; // x19

  v4 = objc_retain(a3);
  v5 = v4;
  if ( v4 && objc_msgSend(v4, "length") )
  {
    if ( -[NSMutableData length](self, "length") )
      -[NSMutableData replaceBytesInRange:withBytes:length:](
        self,
        "replaceBytesInRange:withBytes:length:",
        0,
        0,
        objc_msgSend(objc_retainAutorelease(v5), "bytes"),
        objc_msgSend(v5, "length"));
    else
      -[NSMutableData appendData:](self, "appendData:", v5);
  }
  objc_release(v5);
}
