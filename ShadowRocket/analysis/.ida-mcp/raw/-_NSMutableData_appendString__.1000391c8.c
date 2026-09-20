// -[NSMutableData appendString:] @ 0x1000391c8
void __cdecl -[NSMutableData appendString:](NSMutableData *self, SEL a2, id a3)
{
  id v5; // x0
  const char *v6; // x19

  v5 = objc_retainAutorelease(a3);
  v6 = (const char *)objc_msgSend(a3, "UTF8String");
  -[NSMutableData appendBytes:length:](self, "appendBytes:length:", v6, strlen(v6));
}
