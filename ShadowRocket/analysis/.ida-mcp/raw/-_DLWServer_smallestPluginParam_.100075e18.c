// -[DLWServer smallestPluginParam] @ 0x100075e18
id __cdecl -[DLWServer smallestPluginParam](DLWServer *self, SEL a2)
{
  void *v3; // x19
  NSDictionary *v4; // x21
  id v5; // x19
  NSString *v6; // x21
  unsigned int v7; // w22
  NSDictionary *v8; // x20
  id v9; // x21
  NSNumber *v10; // x22
  void *v11; // x20
  _QWORD v13[4]; // [xsp+8h] [xbp-48h] BYREF
  id v14; // [xsp+28h] [xbp-28h]

  v3 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, a2);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
  v13[0] = _NSConcreteStackBlock;
  v13[1] = 3254779904LL;
  v13[2] = sub_100075FA4;
  v13[3] = &unk_100719130;
  v5 = objc_retain(v3);
  v14 = v5;
  -[NSDictionary enumerateKeysAndObjectsUsingBlock:](v4, "enumerateKeysAndObjectsUsingBlock:", v13);
  objc_release(v4);
  if ( objc_msgSend(v5, "count") )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWServer plugin](self, "plugin"));
    v7 = -[NSString isEqualToString:](v6, "isEqualToString:", CFSTR("kcptun"));
    objc_release(v6);
    if ( v7 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](self, "pluginParam"));
      v9 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v8, "objectForKeyedSubscript:", CFSTR("nocomp")));
      if ( v9 )
      {
        objc_msgSend(v5, "setObject:forKeyedSubscript:", v9, CFSTR("nocomp"));
      }
      else
      {
        v10 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
        objc_msgSend(v5, "setObject:forKeyedSubscript:", v10, CFSTR("nocomp"));
        objc_release(v10);
      }
      objc_release(v9);
      objc_release(v8);
    }
  }
  v11 = objc_msgSend(v5, "copy");
  objc_release(v14);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v11);
}
