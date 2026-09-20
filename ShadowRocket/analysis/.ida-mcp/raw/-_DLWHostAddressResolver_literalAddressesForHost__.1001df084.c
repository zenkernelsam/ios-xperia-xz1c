// -[DLWHostAddressResolver literalAddressesForHost:] @ 0x1001df084
id __cdecl -[DLWHostAddressResolver literalAddressesForHost:](DLWHostAddressResolver *self, SEL a2, id a3)
{
  id v3; // x19
  NSString *v4; // x21
  NSString **v5; // x2
  NSArray *v6; // x20
  _BYTE v8[16]; // [xsp+4h] [xbp-7Ch] BYREF
  _BYTE v9[4]; // [xsp+14h] [xbp-6Ch] BYREF
  NSString *v10; // [xsp+18h] [xbp-68h] BYREF
  NSString *v11; // [xsp+20h] [xbp-60h] BYREF
  char v12[46]; // [xsp+2Ah] [xbp-56h] BYREF

  v3 = objc_retain(a3);
  if ( inet_pton(2, (const char *)objc_msgSend(objc_retainAutorelease(v3), "UTF8String"), v9) == 1
    && inet_ntop(2, v9, v12, 0x2Eu) )
  {
    v4 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v12));
    v11 = v4;
    v5 = &v11;
  }
  else
  {
    if ( inet_pton(30, (const char *)objc_msgSend(objc_retainAutorelease(v3), "UTF8String"), v8) != 1
      || !inet_ntop(30, v8, v12, 0x2Eu) )
    {
      v6 = (NSArray *)objc_retain(__NSArray0__);
      goto LABEL_9;
    }
    v4 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v12));
    v10 = v4;
    v5 = &v10;
  }
  v6 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v5, 1));
  objc_release(v4);
LABEL_9:
  objc_release(v3);
  return objc_autoreleaseReturnValue(v6);
}
