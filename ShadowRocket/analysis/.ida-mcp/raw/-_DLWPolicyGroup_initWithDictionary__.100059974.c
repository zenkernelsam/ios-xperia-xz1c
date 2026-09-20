// -[DLWPolicyGroup initWithDictionary:] @ 0x100059974
DLWPolicyGroup *__cdecl -[DLWPolicyGroup initWithDictionary:](DLWPolicyGroup *self, SEL a2, id a3)
{
  id v4; // x19
  DLWPolicyGroup *v5; // x20
  void *v6; // x21
  void *v7; // x22
  __int64 v8; // x0
  void *v9; // x23
  __int64 v10; // x0
  void *v11; // x23
  void *v12; // x24
  NSArray *v13; // x0
  NSArray *items; // x8
  void *v15; // x24
  id v16; // x23

  v4 = objc_retain(a3);
  v5 = -[DLWPolicyGroup init](self, "init");
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("type")));
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("name")));
    v8 = objc_opt_class(&OBJC_CLASS___NSString);
    if ( (objc_opt_isKindOfClass(v6, v8) & 1) != 0 )
    {
      v9 = objc_msgSend(v6, "copy");
      -[DLWPolicyGroup setType:](v5, "setType:", v9);
      objc_release(v9);
    }
    else
    {
      -[DLWPolicyGroup setType:](v5, "setType:", CFSTR("select"));
    }
    v10 = objc_opt_class(&OBJC_CLASS___NSString);
    if ( (objc_opt_isKindOfClass(v7, v10) & 1) != 0 )
    {
      v11 = objc_msgSend(v7, "copy");
      -[DLWPolicyGroup setName:](v5, "setName:", v11);
      objc_release(v11);
    }
    else
    {
      -[DLWPolicyGroup setName:](v5, "setName:", &stru_100735290);
    }
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("items")));
    v13 = (NSArray *)objc_retainAutoreleasedReturnValue(
                       +[DLWPolicyGroup stringItemsFromObject:](
                         &OBJC_CLASS___DLWPolicyGroup,
                         "stringItemsFromObject:",
                         v12));
    items = v5->items;
    v5->items = v13;
    objc_release(items);
    objc_release(v12);
    v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "objectForKeyedSubscript:", CFSTR("parameters")));
    v16 = objc_retainAutoreleasedReturnValue(+[DLWPolicyGroup parametersFromObject:](&OBJC_CLASS___DLWPolicyGroup, "parametersFromObject:", v15));
    -[DLWPolicyGroup setParameters:](v5, "setParameters:", v16);
    objc_release(v16);
    objc_release(v15);
    objc_release(v7);
    objc_release(v6);
  }
  objc_release(v4);
  return v5;
}
