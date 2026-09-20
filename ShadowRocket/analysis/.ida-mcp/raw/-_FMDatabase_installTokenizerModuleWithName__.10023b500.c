// -[FMDatabase installTokenizerModuleWithName:] @ 0x10023b500
bool __cdecl -[FMDatabase installTokenizerModuleWithName:](FMDatabase *self, SEL a2, id a3)
{
  id v4; // x21
  NSData *v5; // x19
  id v6; // x20
  unsigned int v7; // w21
  void *v9; // [xsp+18h] [xbp-28h] BYREF

  v9 = &unk_10071EBD0;
  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v9, 8));
  v6 = objc_retainAutoreleasedReturnValue(-[FMDatabase executeQuery:](self, "executeQuery:", CFSTR("SELECT fts3_tokenizer(?, ?)"), v4, v5));
  objc_release(v4);
  v7 = (unsigned int)objc_msgSend(v6, "next");
  if ( v7 )
    objc_msgSend(v6, "close");
  objc_release(v6);
  objc_release(v5);
  return v7;
}
