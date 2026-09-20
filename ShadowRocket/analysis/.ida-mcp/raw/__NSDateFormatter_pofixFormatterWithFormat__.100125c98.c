// +[NSDateFormatter pofixFormatterWithFormat:] @ 0x100125c98
id __cdecl +[NSDateFormatter pofixFormatterWithFormat:](id a1, SEL a2, id a3)
{
  id v3; // x20
  id v4; // x19
  void *v5; // x21

  v3 = objc_retain(a3);
  v4 = objc_alloc_init((Class)&OBJC_CLASS___NSDateFormatter);
  v5 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSLocale), "initWithLocaleIdentifier:", CFSTR("en_US_POSIX"));
  objc_msgSend(v4, "setLocale:", v5);
  objc_release(v5);
  objc_msgSend(v4, "setDateFormat:", v3);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}
