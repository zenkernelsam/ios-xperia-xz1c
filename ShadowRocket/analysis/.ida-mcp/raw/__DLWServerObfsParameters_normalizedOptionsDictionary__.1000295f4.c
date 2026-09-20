// +[DLWServerObfsParameters normalizedOptionsDictionary:] @ 0x1000295f4
id __cdecl +[DLWServerObfsParameters normalizedOptionsDictionary:](id a1, SEL a2, id a3)
{
  id v3; // x19
  __int64 v4; // x0
  NSMutableDictionary *v5; // x20
  _QWORD v7[4]; // [xsp+8h] [xbp-38h] BYREF
  id v8; // [xsp+28h] [xbp-18h]

  v3 = objc_retain(a3);
  v4 = objc_opt_class(&OBJC_CLASS___NSDictionary);
  if ( (objc_opt_isKindOfClass(v3, v4) & 1) != 0 && objc_msgSend(v3, "count") )
  {
    v7[0] = _NSConcreteStackBlock;
    v7[1] = 3254779904LL;
    v7[2] = sub_1000296DC;
    v7[3] = &unk_100719130;
    v5 = objc_retain(
           objc_retainAutoreleasedReturnValue(
             +[NSMutableDictionary dictionaryWithCapacity:](
               &OBJC_CLASS___NSMutableDictionary,
               "dictionaryWithCapacity:",
               objc_msgSend(v3, "count"))));
    v8 = v5;
    objc_msgSend(v3, "enumerateKeysAndObjectsUsingBlock:", v7);
    objc_release(v8);
  }
  else
  {
    v5 = (NSMutableDictionary *)objc_retain(__NSDictionary0__);
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v5);
}
