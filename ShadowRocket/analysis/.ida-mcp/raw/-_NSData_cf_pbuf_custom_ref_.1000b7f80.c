// -[NSData cf_pbuf_custom_ref] @ 0x1000b7f80
pbuf *__cdecl -[NSData cf_pbuf_custom_ref](NSData *self, SEL a2)
{
  NSData *v2; // x19
  const UInt8 *BytePtr; // x21
  unsigned __int16 Length; // w22
  void *v5; // x0
  void *v6; // x20
  pbuf *result; // x0

  v2 = objc_retain(self);
  BytePtr = CFDataGetBytePtr((CFDataRef)v2);
  Length = CFDataGetLength((CFDataRef)v2);
  v5 = malloc(0x28u);
  if ( v5 )
  {
    v6 = v5;
    *((_QWORD *)v5 + 3) = sub_1000B8018;
    *((_QWORD *)v5 + 4) = v2;
    result = (pbuf *)pbuf_alloced_custom(0, Length, 65, v5, BytePtr, Length);
    if ( result )
      return result;
    CFRelease(v2);
    free(v6);
  }
  else
  {
    CFRelease(v2);
  }
  return 0;
}
