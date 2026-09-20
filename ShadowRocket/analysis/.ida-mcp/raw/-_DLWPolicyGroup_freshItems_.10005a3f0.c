// -[DLWPolicyGroup freshItems] @ 0x10005a3f0
id __cdecl -[DLWPolicyGroup freshItems](DLWPolicyGroup *self, SEL a2)
{
  void *v3; // x0
  void *v4; // x21
  id v5; // x20
  NSMutableDictionary *v6; // x21
  void *v7; // x22
  unsigned int v8; // w23
  NSMutableDictionary *v9; // x22
  void *v10; // x24
  void *v11; // x21
  __int64 v12; // x24
  NSRegularExpression *v13; // x22
  int v14; // w8
  id v15; // x25
  void *v16; // x0
  id v17; // x23
  void *v18; // x24
  void *v19; // x0
  void *v20; // x23
  void *v21; // x2
  NSArray *v22; // x23
  void *v23; // x0
  void *v24; // x25
  id v25; // x26

  os_unfair_lock_lock(&self->_lock);
  v3 = -[NSArray copy](self->items, "copy");
  v4 = v3;
  if ( !v3 )
    v3 = (void *)__NSArray0__;
  v5 = objc_retain(v3);
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup parameters](self, "parameters"));
  v7 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v6, "objectForKeyedSubscript:", CFSTR("use")));
  v8 = (unsigned int)objc_msgSend(v7, "isEqualToString:", CFSTR("true"));
  objc_release(v7);
  objc_release(v6);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup parameters](self, "parameters"));
  v10 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v9, "objectForKeyedSubscript:", CFSTR("policy-regex-filter")));
  v11 = objc_msgSend(v10, "copy");
  objc_release(v10);
  objc_release(v9);
  if ( -[NSString isEqualToString:](self->_type, "isEqualToString:", CFSTR("select")) )
    v12 = 0;
  else
    v12 = (unsigned int)-[NSString isEqualToString:](self->_type, "isEqualToString:", CFSTR("fallback")) ^ 1;
  os_unfair_lock_unlock(&self->_lock);
  if ( objc_msgSend(v11, "length") )
    v13 = objc_retainAutoreleasedReturnValue(
            +[NSRegularExpression regularExpressionWithPattern:options:error:](
              &OBJC_CLASS___NSRegularExpression,
              "regularExpressionWithPattern:options:error:",
              v11,
              0,
              0));
  else
    v13 = 0;
  if ( v13 )
    v14 = 1;
  else
    v14 = v8;
  if ( v14 != 1 )
    goto LABEL_16;
  if ( !v8 )
  {
    v15 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
    v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "serverNamesWithRegex:sorted:", v13, v12));
    goto LABEL_18;
  }
  if ( !objc_msgSend(v5, "count") )
  {
LABEL_16:
    v17 = objc_retain(v5);
    goto LABEL_19;
  }
  v15 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
  v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "subscribeChildrenNamesWithNames:regex:sorted:", v5, v13, v12));
LABEL_18:
  v17 = v16;
  objc_release(v15);
LABEL_19:
  v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "valueForKey:", CFSTR("uppercaseString")));
  objc_release(v17);
  os_unfair_lock_lock(&self->_lock);
  v19 = objc_msgSend(v18, "copy");
  v20 = v19;
  if ( v19 )
    v21 = v19;
  else
    v21 = (void *)__NSArray0__;
  -[DLWPolicyGroup setLastItems:](self, "setLastItems:", v21);
  objc_release(v20);
  v22 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup lastItems](self, "lastItems"));
  v23 = -[NSArray copy](v22, "copy");
  v24 = v23;
  if ( !v23 )
    v23 = (void *)__NSArray0__;
  v25 = objc_retain(v23);
  objc_release(v24);
  objc_release(v22);
  os_unfair_lock_unlock(&self->_lock);
  objc_release(v18);
  objc_release(v13);
  objc_release(v5);
  objc_release(v11);
  return objc_autoreleaseReturnValue(v25);
}
