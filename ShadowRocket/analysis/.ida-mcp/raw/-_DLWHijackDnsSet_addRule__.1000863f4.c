// -[DLWHijackDnsSet addRule:] @ 0x1000863f4
void __cdecl -[DLWHijackDnsSet addRule:](DLWHijackDnsSet *self, SEL a2, id a3)
{
  void *v4; // x19
  void *v5; // x22
  unsigned __int16 v6; // w21
  void *v7; // x22
  unsigned int v8; // w23
  void *v9; // x23
  __int64 v10; // x22
  NSNumber *v11; // x21
  NSMutableDictionary *map; // x20
  NSNumber *v13; // x22

  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "componentsSeparatedByString:", CFSTR(":")));
  if ( objc_msgSend(v4, "count") == (void *)2 )
  {
    v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "lastObject"));
    v6 = (unsigned __int16)objc_msgSend(v5, "intValue");
    objc_release(v5);
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "firstObject"));
    v8 = (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("*"));
    objc_release(v7);
    if ( v8 )
    {
      -[NSMutableIndexSet addIndex:](self->_set, "addIndex:", v6);
    }
    else
    {
      v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "firstObject"));
      v10 = inet_addr((const char *)objc_msgSend(objc_retainAutorelease(v9), "UTF8String"));
      objc_release(v9);
      if ( (_DWORD)v10 )
      {
        v11 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedShort:](&OBJC_CLASS___NSNumber, "numberWithUnsignedShort:", v6));
        map = self->_map;
        v13 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v10));
        -[NSMutableDictionary setObject:forKeyedSubscript:](map, "setObject:forKeyedSubscript:", v11, v13);
        objc_release(v13);
        objc_release(v11);
      }
    }
  }
  objc_release(v4);
}
