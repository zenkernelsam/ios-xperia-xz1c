// -[DLWRuleManager parseGeoips] @ 0x10008e254
void __cdecl -[DLWRuleManager parseGeoips](DLWRuleManager *self, SEL a2)
{
  id v3; // x20
  __int64 v4; // x0
  NSDictionary *v5; // x21
  _QWORD v6[5]; // [xsp+8h] [xbp-48h] BYREF

  -[DLWRuleManager setMinGeoipValue:](self, "setMinGeoipValue:", 0xFFFFFFFFLL);
  -[DLWRuleManager setMaxGeoipValue:](self, "setMaxGeoipValue:", 0);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager objectForKey:](self, "objectForKey:", CFSTR("geoips")));
  if ( v3 && (v4 = objc_opt_class(&OBJC_CLASS___NSDictionary), (objc_opt_isKindOfClass(v3, v4) & 1) != 0) )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[NSDictionary dictionaryWithDictionary:](&OBJC_CLASS___NSDictionary, "dictionaryWithDictionary:", v3));
    -[DLWRuleManager setGeoips:](self, "setGeoips:", v5);
    objc_release(v5);
    v6[0] = _NSConcreteStackBlock;
    v6[1] = 3254779904LL;
    v6[2] = sub_10008E354;
    v6[3] = &unk_100719130;
    v6[4] = self;
    objc_msgSend(v3, "enumerateKeysAndObjectsUsingBlock:", v6);
  }
  else
  {
    -[DLWRuleManager setGeoips:](self, "setGeoips:", __NSDictionary0__);
  }
  objc_release(v3);
}
