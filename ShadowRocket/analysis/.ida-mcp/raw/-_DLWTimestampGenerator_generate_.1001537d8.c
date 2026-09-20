// -[DLWTimestampGenerator generate] @ 0x1001537d8
id __cdecl -[DLWTimestampGenerator generate](DLWTimestampGenerator *self, SEL a2)
{
  NSDate *v2; // x19
  double v3; // d0
  unsigned __int64 v4; // x20
  unsigned __int64 v6; // [xsp+8h] [xbp-18h] BYREF

  v2 = objc_retainAutoreleasedReturnValue(+[NSDate date](&OBJC_CLASS___NSDate, "date"));
  -[NSDate timeIntervalSince1970](v2, "timeIntervalSince1970");
  v4 = (unsigned __int64)v3;
  objc_release(v2);
  v6 = bswap64(v4);
  return objc_autoreleaseReturnValue(objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v6, 8)));
}
