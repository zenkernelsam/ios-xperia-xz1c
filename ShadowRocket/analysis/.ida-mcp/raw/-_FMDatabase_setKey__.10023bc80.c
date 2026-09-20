// -[FMDatabase setKey:] @ 0x10023bc80
bool __cdecl -[FMDatabase setKey:](FMDatabase *self, SEL a2, id a3)
{
  id v5; // x0
  id v6; // x19
  void *v7; // x22
  const char *v8; // x23
  NSData *v9; // x19

  v5 = objc_retainAutorelease(a3);
  v6 = objc_retain(a3);
  v7 = objc_msgSend(v6, "UTF8String");
  v8 = (const char *)objc_msgSend(objc_retainAutorelease(v6), "UTF8String");
  objc_release(v6);
  v9 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v7, strlen(v8)));
  LOBYTE(self) = -[FMDatabase setKeyWithData:](self, "setKeyWithData:", v9);
  objc_release(v9);
  return (char)self;
}
