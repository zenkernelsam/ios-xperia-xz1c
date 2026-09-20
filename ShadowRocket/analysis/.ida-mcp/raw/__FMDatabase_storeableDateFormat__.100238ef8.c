// +[FMDatabase storeableDateFormat:] @ 0x100238ef8
id __cdecl +[FMDatabase storeableDateFormat:](id a1, SEL a2, id a3)
{
  id v3; // x20
  void *v4; // x19
  NSTimeZone *v5; // x20
  void *v6; // x20

  v3 = objc_retain(a3);
  v4 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSDateFormatter), "init");
  objc_msgSend(v4, "setDateFormat:", v3);
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(+[NSTimeZone timeZoneForSecondsFromGMT:](&OBJC_CLASS___NSTimeZone, "timeZoneForSecondsFromGMT:", 0));
  objc_msgSend(v4, "setTimeZone:", v5);
  objc_release(v5);
  v6 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSLocale), "initWithLocaleIdentifier:", CFSTR("en_US"));
  objc_msgSend(v4, "setLocale:", v6);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v4);
}
