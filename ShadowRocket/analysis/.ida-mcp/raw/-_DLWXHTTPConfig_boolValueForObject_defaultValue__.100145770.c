// -[DLWXHTTPConfig boolValueForObject:defaultValue:] @ 0x100145770
bool __cdecl -[DLWXHTTPConfig boolValueForObject:defaultValue:](DLWXHTTPConfig *self, SEL a2, id a3, bool a4)
{
  int v4; // w20
  id v5; // x19
  __int64 v6; // x0
  __int64 v7; // x0
  void *v8; // x21

  v4 = a4;
  v5 = objc_retain(a3);
  v6 = objc_opt_class(&OBJC_CLASS___NSNumber);
  if ( (objc_opt_isKindOfClass(v5, v6) & 1) != 0 )
  {
    LOBYTE(v4) = (unsigned __int8)objc_msgSend(v5, "boolValue");
  }
  else
  {
    v7 = objc_opt_class(&OBJC_CLASS___NSString);
    if ( (objc_opt_isKindOfClass(v5, v7) & 1) != 0 && objc_msgSend(v5, "length") )
    {
      v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "lowercaseString"));
      if ( ((unsigned int)objc_msgSend(v8, "isEqualToString:", CFSTR("true")) & 1) != 0
        || ((unsigned int)objc_msgSend(v8, "isEqualToString:", CFSTR("yes")) & 1) != 0
        || ((unsigned int)objc_msgSend(v8, "isEqualToString:", CFSTR("1")) & 1) != 0 )
      {
        LOBYTE(v4) = 1;
      }
      else if ( ((unsigned int)objc_msgSend(v8, "isEqualToString:", CFSTR("false")) & 1) != 0
             || ((unsigned int)objc_msgSend(v8, "isEqualToString:", CFSTR("no")) & 1) != 0 )
      {
        LOBYTE(v4) = 0;
      }
      else
      {
        v4 &= ~(unsigned int)objc_msgSend(v8, "isEqualToString:", CFSTR("0"));
      }
      objc_release(v8);
    }
  }
  objc_release(v5);
  return v4;
}
