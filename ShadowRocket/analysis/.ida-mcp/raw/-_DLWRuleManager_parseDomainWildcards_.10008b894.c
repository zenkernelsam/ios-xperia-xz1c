// -[DLWRuleManager parseDomainWildcards] @ 0x10008b894
void __cdecl -[DLWRuleManager parseDomainWildcards](DLWRuleManager *self, SEL a2)
{
  id v3; // x19
  __int64 v4; // x0
  NSArray *v5; // x21
  __int64 v6; // x0
  _QWORD v7[4]; // [xsp+8h] [xbp-48h] BYREF
  id v8; // [xsp+28h] [xbp-28h]

  v3 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager objectForKey:](self, "objectForKey:", CFSTR("domain-wildcards")));
  if ( !v3 )
    goto LABEL_7;
  v4 = objc_opt_class(&OBJC_CLASS___NSArray);
  if ( (objc_opt_isKindOfClass(v3, v4) & 1) == 0 )
  {
    v6 = objc_opt_class(&OBJC_CLASS___NSDictionary);
    if ( (objc_opt_isKindOfClass(v3, v6) & 1) != 0 )
    {
      v7[0] = _NSConcreteStackBlock;
      v7[1] = 3254779904LL;
      v7[2] = sub_10008B9DC;
      v7[3] = &unk_100719130;
      v8 = objc_retainAutoreleasedReturnValue(
             +[NSMutableArray arrayWithCapacity:](
               &OBJC_CLASS___NSMutableArray,
               "arrayWithCapacity:",
               objc_msgSend(v3, "count")));
      v5 = (NSArray *)objc_retain(v8);
      objc_msgSend(v3, "enumerateKeysAndObjectsUsingBlock:", v7);
      -[DLWRuleManager setDomainWildcards:](self, "setDomainWildcards:", v5);
      objc_release(v8);
      goto LABEL_6;
    }
LABEL_7:
    -[DLWRuleManager setDomainWildcards:](self, "setDomainWildcards:", __NSArray0__);
    goto LABEL_8;
  }
  v5 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithArray:](&OBJC_CLASS___NSArray, "arrayWithArray:", v3));
  -[DLWRuleManager setDomainWildcards:](self, "setDomainWildcards:", v5);
LABEL_6:
  objc_release(v5);
LABEL_8:
  objc_release(v3);
}
