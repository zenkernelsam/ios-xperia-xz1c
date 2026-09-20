// +[DLWPolicyGroup parametersFromObject:] @ 0x100059458
id __cdecl +[DLWPolicyGroup parametersFromObject:](id a1, SEL a2, id a3)
{
  id v3; // x19
  void *v4; // x20
  __int64 v5; // x0
  _QWORD v7[4]; // [xsp+8h] [xbp-38h] BYREF
  id v8; // [xsp+28h] [xbp-18h]

  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
  v5 = objc_opt_class(&OBJC_CLASS___NSDictionary);
  if ( (objc_opt_isKindOfClass(v3, v5) & 1) != 0 )
  {
    v7[0] = _NSConcreteStackBlock;
    v7[1] = 3254779904LL;
    v7[2] = sub_100059510;
    v7[3] = &unk_100719130;
    v8 = objc_retain(v4);
    objc_msgSend(v3, "enumerateKeysAndObjectsUsingBlock:", v7);
    objc_release(v8);
  }
  objc_release(v3);
  return objc_autoreleaseReturnValue(v4);
}
