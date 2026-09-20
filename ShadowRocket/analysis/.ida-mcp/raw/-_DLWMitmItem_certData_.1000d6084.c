// -[DLWMitmItem certData] @ 0x1000d6084
id __cdecl -[DLWMitmItem certData](DLWMitmItem *self, SEL a2)
{
  int v2; // w19
  id v3; // x0
  __int64 v5; // [xsp+8h] [xbp-18h] BYREF

  v5 = 0;
  v2 = sub_10030B160(self->cert, &v5);
  v3 = objc_alloc((Class)&OBJC_CLASS___NSData);
  return objc_autoreleaseReturnValue(objc_msgSend(v3, "initWithBytesNoCopy:length:deallocator:", v5, v2, &stru_10071B418));
}
