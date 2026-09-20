// -[DLWCert getDateFromASN1Time:] @ 0x100190484
id __cdecl -[DLWCert getDateFromASN1Time:](DLWCert *self, SEL a2, asn1_string_st *a3)
{
  __int64 v3; // x0
  NSString *v4; // x19
  id v5; // x20
  NSString *v6; // x21
  NSString *v7; // x21
  NSString *v8; // x21
  NSString *v9; // x21
  NSString *v10; // x21
  NSString *v11; // x21
  NSCalendar *v12; // x22
  NSDate *v13; // x21

  if ( a3 && (v3 = sub_1002999C0(a3, 0)) != 0 )
  {
    v4 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", sub_1002537C0(v3)));
    v5 = objc_alloc_init((Class)&OBJC_CLASS___NSDateComponents);
    v6 = objc_retainAutoreleasedReturnValue(-[NSString substringWithRange:](v4, "substringWithRange:", 0, 4));
    objc_msgSend(v5, "setYear:", -[NSString intValue](v6, "intValue"));
    objc_release(v6);
    v7 = objc_retainAutoreleasedReturnValue(-[NSString substringWithRange:](v4, "substringWithRange:", 4, 2));
    objc_msgSend(v5, "setMonth:", -[NSString intValue](v7, "intValue"));
    objc_release(v7);
    v8 = objc_retainAutoreleasedReturnValue(-[NSString substringWithRange:](v4, "substringWithRange:", 6, 2));
    objc_msgSend(v5, "setDay:", -[NSString intValue](v8, "intValue"));
    objc_release(v8);
    v9 = objc_retainAutoreleasedReturnValue(-[NSString substringWithRange:](v4, "substringWithRange:", 8, 2));
    objc_msgSend(v5, "setHour:", -[NSString intValue](v9, "intValue"));
    objc_release(v9);
    v10 = objc_retainAutoreleasedReturnValue(-[NSString substringWithRange:](v4, "substringWithRange:", 10, 2));
    objc_msgSend(v5, "setMinute:", -[NSString intValue](v10, "intValue"));
    objc_release(v10);
    v11 = objc_retainAutoreleasedReturnValue(-[NSString substringWithRange:](v4, "substringWithRange:", 12, 2));
    objc_msgSend(v5, "setSecond:", -[NSString intValue](v11, "intValue"));
    objc_release(v11);
    v12 = objc_retainAutoreleasedReturnValue(+[NSCalendar currentCalendar](&OBJC_CLASS___NSCalendar, "currentCalendar"));
    v13 = objc_retainAutoreleasedReturnValue(-[NSCalendar dateFromComponents:](v12, "dateFromComponents:", v5));
    objc_release(v12);
    objc_release(v5);
    objc_release(v4);
  }
  else
  {
    v13 = 0;
  }
  return objc_autoreleaseReturnValue(v13);
}
